#include "GameScene.h"
#include "OrbitWeapon.h"
#include "ProjectileWeapon.h"
#include "SoundManager.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <random>

using namespace KamataEngine;

namespace {
const float kFadeDuration = 1.0f;
const float kSpawnRadius = 30.0f; // プレイヤーからの出現距離
const int kMaxEnemies = 120;      // 同時に存在できる敵の上限(重くならないように)

// ---------------- ボス・スコア ----------------
const float kBossSpawnRadius = 25.0f; // ボスの出現距離
const int kBossBaseHp = 150;          // 最初のボスのHP
const int kBossHpStep = 100;          // 2体目以降、1体ごとに増えるHP
const int kBossBaseScore = 1000;      // ボスを倒したときの基本スコア(何体目かを掛ける)
const int kWaveBonus = 100;           // 新しいウェーブに入るたびの加点(ウェーブ数を掛ける)
const float kBossWarnY = 345.0f;      // 「BOSS WAVE!」の高さ
const float kBossWarnWidth = 560.0f;
const float kBossWarnHeight = 90.0f;
const char* const kBestScoreFile = "highscore.txt"; // ベストスコアの保存先

// ベストスコアを読み込む(ファイルがなければ0)
int LoadBestScore() {
	std::ifstream file(kBestScoreFile);
	int value = 0;
	if (file) {
		file >> value;
	}
	return (std::max)(value, 0);
}

// ベストスコアを保存する
void SaveBestScore(int score) {
	std::ofstream file(kBestScoreFile);
	if (file) {
		file << score;
	}
}

// ---------------- ウェーブ表示のレイアウト(ピクセル) ----------------
const float kWaveLabelWidth = 240.0f; // 「WAVE」画像のサイズ
const float kWaveDigitWidth = 56.0f;  // 数字1文字の画像サイズ
const float kWaveImageHeight = 90.0f;
const float kWaveGap = 24.0f;   // 「WAVE」と数字の間
const float kBannerY = 250.0f;  // 画面中央のバナーの高さ
const float kBannerTime = 2.6f; // バナーを表示する時間(秒)
const float kHudY = 36.0f;      // 画面上部の表示の高さ
const float kHudScale = 0.4f;   // 画面上部の表示の大きさ

// ---------------- レベルアップ画面のレイアウト(ピクセル) ----------------
const float kScreenWidth = 1280.0f;
const float kScreenHeight = 720.0f;
const float kDamageFlashTime = 0.45f; // 被ダメージの赤い演出の長さ(秒)
const float kCardWidth = 340.0f;
const float kCardHeight = 400.0f;
const float kCardCenterY = 400.0f; // カードの中心の高さ
const float kCardGap = 380.0f;     // カード同士の中心の間隔
const float kCursorWidth = 368.0f; // 選択枠の画像サイズ
const float kCursorHeight = 428.0f;
const float kLabelWidth = 316.0f; // 名前と説明の画像サイズ
const float kLabelHeight = 260.0f;
const float kLabelOffsetY = 20.0f; // カード中心からの位置
const float kKeySize = 64.0f;      // 数字バッジ
const float kKeyOffsetX = -130.0f;
const float kKeyOffsetY = -165.0f;
const float kPipSize = 26.0f; // レベルの丸
const float kPipSpacing = 36.0f;
const float kPipOffsetY = 170.0f;
const float kTitleY = 100.0f;
const float kHintY = 660.0f;
const float kLevelUpIntroTime = 0.25f; // 画面が開く演出の長さ(秒)
const float kSelectedScale = 1.06f;    // 選択中のカードの拡大率
} // namespace

void GameScene::Initialize() {
	// --- モデルの読み込み ---
	modelPlayer_ = Model::CreateFromOBJ("banana", true);
	modelPlayerAttack_ = Model::CreateFromOBJ("hit_effect", true);
	modelSkydome_ = Model::CreateFromOBJ("skydome", true);
	modelEnemy_ = Model::CreateFromOBJ("bananaOre", true);
	modelBoss_ = Model::CreateFromOBJ("bananaOreBoss", true);
	modelDeathParticles_ = Model::CreateFromOBJ("deathParticle", true);
	modelHitEffect_ = Model::CreateFromOBJ("particle", true);
	modelBananaShot_ = Model::CreateFromOBJ("bananaShot", true);
	modelBananaPeel_ = Model::CreateFromOBJ("bananaPeel", true);
	modelEnemyTank_ = Model::CreateFromOBJ("bananaOreTank", true);
	modelEnemyRush_ = Model::CreateFromOBJ("bananaOreRush", true);
	modelGround_ = Model::CreateFromOBJ("ground", true);
	modelBossBullet_ = Model::CreateFromOBJ("bossBullet", true);
	modelTelegraphCircle_ = Model::CreateFromOBJ("telegraphCircle", true);
	modelTelegraphLine_ = Model::CreateFromOBJ("telegraphLine", true);

	// --- カメラの初期化 ---
	camera_.Initialize();

	// エフェクトの静的メンバ初期化
	HitEffect::SetModel(modelHitEffect_);
	HitEffect::SetCamera(&camera_);

	// プレイヤーの生成と初期化（座標を原点周辺に固定）
	player_ = new Player();
	player_->Initialize(modelPlayer_, modelPlayerAttack_, &camera_, {0.0f, 0.0f, 0.0f});

	// 初期武器(以降はレベルアップで強化・追加)
	player_->AddWeapon(std::make_unique<ProjectileWeapon>(modelBananaShot_, &camera_));

	// 地面(プレイヤーについてくる)
	ground_.Initialize(modelGround_, &camera_, FieldGround::kPlayGroundY);
	ground_.Update(player_->GetWorldPosition());

	// --- カメラコントローラーの設定 ---
	cameraController_ = new CameraController();
	cameraController_->Initialize(&camera_);
	cameraController_->SetTarget(player_);

	cameraController_->Reset();

	// --- デバッグ用カメラの設定 ---
	debugCamera_ = new DebugCamera(1280, 720);

	// --- スカイドーム（背景）の設定 ---
	skydome_ = new Skydome();
	skydome_->Initialize(modelSkydome_, &camera_);

	float farZValue = 1000.0f;
	camera_.farZ = farZValue;
	debugCamera_->SetFarZ(farZValue);

	// --- ボスはウェーブの進行で出現する ---
	bossEnemy_ = nullptr;

	// --- パーティクルの設定 ---
	deathParticles_ = new DeathParticles;
	deathParticles_->Initialize(modelDeathParticles_, &camera_, {0.0f, 0.0f, 0.0f});

	// --- フェードの初期化と開始 ---
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, kFadeDuration);

	// --- ローグライク要素の初期化 ---
	killCount_ = 0;
	playerLevel_ = 1;
	nextLevelKills_ = 5;
	waveManager_.Initialize();
	bannerTimer_ = -1.0f;

	// --- スコア・タイム・HUD ---
	score_ = 0;
	playTime_ = 0.0f;
	bestScore_ = LoadBestScore();
	showResult_ = false;
	bossIndex_ = 0;
	hud_.Initialize();

	// --- レベルアップ画面の準備 ---
	InitializeLevelUpUI();
	InitializeWaveUI();
	InitializeDamageEffect();

	// BGM(音の読み込みは最初の1回だけ)
	SoundManager::GetInstance()->Initialize();
	SoundManager::GetInstance()->PlayBGM(SoundManager::BGM::kPlay, 0.8f);

	phase_ = Phase::kFadeIn;
	finished_ = false;
}

void GameScene::Update() {
	if (fade_) {
		fade_->Update();
	}

	SoundManager::GetInstance()->Update(1.0f / 60.0f);

	// 被ダメージの演出(HPが減ったのを見つけて、赤い画面や揺れを始める)
	UpdateDamageEffect();

	// 地面はプレイヤーを追いかける
	if (player_) {
		ground_.Update(player_->GetWorldPosition());
	}

#ifdef _DEBUG
	if (Input::GetInstance()->TriggerKey(DIK_Y)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
	}
#endif

	switch (phase_) {
	case GameScene::Phase::kFadeIn:
		player_->Update();
		if (!isDebugCameraActive_) {
			cameraController_->Update();
			camera_.matView = cameraController_->GetCamera().matView;
			camera_.matProjection = cameraController_->GetCamera().matProjection;
			ApplyCameraShake();
			camera_.TransferMatrix();
		}

		if (fade_ && fade_->IsFinished()) {
			fade_->Stop();
			phase_ = Phase::kPlay;
		}
		break;

	case GameScene::Phase::kPlay:
		skydome_->Update();
		player_->Update();

		// 武器の自動攻撃
		player_->UpdateWeapons(enemies_, bossEnemy_, this);

		// タイムを進める
		playTime_ += 1.0f / 60.0f;

		// 倒した敵のスコアを加算する
		for (Enemy* enemy : enemies_) {
			if (enemy->ConsumeKilled()) {
				SoundManager::GetInstance()->PlaySE(SoundManager::SE::kEnemyDie);
				AddKillScore(enemy->GetScoreValue());
			}
		}

		// ウェーブの進行と敵の出現
		{
			std::vector<WaveManager::Spawn> spawns;
			waveManager_.Update(1.0f / 60.0f, spawns);
			for (const WaveManager::Spawn& spawn : spawns) {
				if (static_cast<int>(enemies_.size()) < kMaxEnemies) {
					SpawnEnemy(spawn);
				}
			}
			if (waveManager_.ConsumeWaveStarted()) {
				StartWaveBanner();
				// 新しいウェーブに入ったらボーナス(WAVE 1 は対象外)
				if (waveManager_.GetWave() > 1) {
					score_ += kWaveBonus * (waveManager_.GetWave() - 1);
				}
			}
			// ボスのウェーブが始まったら、ボスを出現させる(前のボスが残っていれば出さない)
			if (waveManager_.ConsumeBossSpawn() && !bossEnemy_) {
				SpawnBoss();
			}
			UpdateWaveUI();
		}

		for (Enemy* enemy : enemies_) {
			if (enemy) {
				enemy->Update(player_);
			}
		}

		if (bossEnemy_) {
			bossEnemy_->Update(player_);
		}

		for (HitEffect* hitEffect : hitEffects_) {
			if (hitEffect) {
				hitEffect->Update();
			}
		}
		hitEffects_.remove_if([](HitEffect* hitEffect) {
			if (hitEffect->IsDead()) {
				delete hitEffect;
				return true;
			}
			return false;
		});

		// 死亡演出が終わった敵を削除し、撃破数を数える
		enemies_.remove_if([this](Enemy* enemy) {
			if (enemy->IsDead()) {
				delete enemy;
				++killCount_;
				return true;
			}
			return false;
		});

		if (bossEnemy_ && bossEnemy_->IsDead()) {
			AddKillScore(kBossBaseScore * bossIndex_);
			killCount_ += 5; // ボスを倒すと、レベルアップが近づく
			delete bossEnemy_;
			bossEnemy_ = nullptr;
			SoundManager::GetInstance()->PlayBGM(SoundManager::BGM::kPlay, 1.0f); // 通常のBGMに戻す
		}

		if (!isDebugCameraActive_) {
			cameraController_->Update();
			camera_.matView = cameraController_->GetCamera().matView;
			camera_.matProjection = cameraController_->GetCamera().matProjection;
			ApplyCameraShake();
			camera_.TransferMatrix();
		}

		CheckAllColisions();

		// 画面上のHP・タイム・スコア・ボスHPを更新する
		{
			HudData hud;
			hud.playerHp = player_->GetHP();
			hud.playerMaxHp = player_->GetMaxHP();
			hud.playTime = playTime_;
			hud.score = score_;
			if (bossEnemy_) {
				hud.showBoss = true;
				hud.bossHp = bossEnemy_->GetHp();
				hud.bossMaxHp = bossEnemy_->GetMaxHp();
			}
			hud_.Update(hud);
		}

		// 撃破数が溜まったらレベルアップ(死亡演出に入った場合は除く)
		if (phase_ == Phase::kPlay && killCount_ >= nextLevelKills_) {
			StartLevelUp();
		}
		break;

	case GameScene::Phase::kLevelUp:
		UpdateLevelUpUI();
		break;

	case GameScene::Phase::kDeath:
		if (modelDeathParticles_) {
			deathParticles_->Update();
		}
		ChangePhase();
		break;

	case GameScene::Phase::kResult:
		hud_.UpdateResult();
		// スペースキーかEnterでタイトルへ戻る
		if (hud_.IsResultReady() && (Input::GetInstance()->TriggerKey(DIK_SPACE) || Input::GetInstance()->TriggerKey(DIK_RETURN))) {
			SoundManager::GetInstance()->PlaySE(SoundManager::SE::kDecide);
			SoundManager::GetInstance()->StopBGM(0.6f);
			if (fade_) {
				fade_->Start(Fade::Status::FadeOut, kFadeDuration);
			}
			phase_ = Phase::kFadeOut;
		}
		break;

	case GameScene::Phase::kFadeOut:
		if (fade_ && fade_->IsFinished()) {
			finished_ = true;
		}
		break;
	}

	if (isDebugCameraActive_) {
		debugCamera_->Update();
		camera_.matView = debugCamera_->GetCamera().matView;
		camera_.matProjection = debugCamera_->GetCamera().matProjection;
		camera_.TransferMatrix();
	}
}

void GameScene::Draw() {
	if (phase_ == Phase::kPlay || phase_ == Phase::kFadeIn || phase_ == Phase::kLevelUp || phase_ == Phase::kDeath) {
		player_->Draw();
		player_->DrawWeapons();
	}

	skydome_->Draw();

	// 地面(キャラクターより奥に描く)
	ground_.Draw();

	for (Enemy* enemy : enemies_) {
		if (enemy) {
			enemy->Draw();
		}
	}

	if (bossEnemy_) {
		bossEnemy_->Draw();
	}

	for (HitEffect* hitEffect : hitEffects_) {
		if (hitEffect) {
			hitEffect->Draw();
		}
	}

	if (modelDeathParticles_) {
		Model::PreDraw();
		deathParticles_->Draw();
		Model::PostDraw();
	}

	// 被ダメージの赤い画面(HUDより奥に表示する)
	if (phase_ == Phase::kPlay || phase_ == Phase::kDeath) {
		DrawDamageEffect();
	}

	// 画面上のHP・タイム・スコア・ボスHP
	if (phase_ == Phase::kPlay || phase_ == Phase::kLevelUp) {
		hud_.Draw();
	}

	if (phase_ == Phase::kPlay) {
		DrawWaveUI();
	}

	if (phase_ == Phase::kLevelUp) {
		DrawLevelUpUI();
	}

	if (showResult_) {
		hud_.DrawResult();
	}

	if (fade_) {
		fade_->Draw();
	}
}

void GameScene::CreateHitEffect(const Vector3& position) {
	HitEffect* newHitEffect = HitEffect::Create(position);
	hitEffects_.push_back(newHitEffect);
}

// =========================================================
// 被ダメージの演出
//   ・画面全体が一瞬赤くなる ・画面のフチが赤くなる ・画面が揺れる ・ハートが揺れる
//   ・HPが残り少ないあいだは、赤いフチがゆっくり点滅する
// =========================================================
void GameScene::InitializeDamageEffect() {
	const uint32_t texWhite = TextureManager::Load("ui/white.png");
	const uint32_t texVignette = TextureManager::Load("ui/damage_vignette.png");

	damageFlash_ = Sprite::Create(texWhite, {0.0f, 0.0f}, {1.0f, 0.1f, 0.1f, 0.0f}, {0.0f, 0.0f});
	damageFlash_->SetSize({kScreenWidth, kScreenHeight});
	damageVignette_ = Sprite::Create(texVignette, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, {0.0f, 0.0f});
	damageVignette_->SetSize({kScreenWidth, kScreenHeight});

	prevPlayerHp_ = player_ ? player_->GetHP() : 0;
	damageFlashTimer_ = 0.0f;
	lowHpPulse_ = 0.0f;
	shakePower_ = 0.0f;
	shakeTimer_ = 0.0f;
	shakeDuration_ = 0.0f;
}

void GameScene::UpdateDamageEffect() {
	if (!player_) {
		return;
	}

	// HPが減った瞬間に、演出を始める
	const int hp = player_->GetHP();
	if (hp < prevPlayerHp_) {
		const int lost = prevPlayerHp_ - hp;
		damageFlashTimer_ = kDamageFlashTime;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kPlayerDamage);
		AddCameraShake(0.35f + 0.15f * static_cast<float>((std::min)(lost, 3)), 0.35f);
		hud_.NotifyDamage(hp);
	}
	if (hp > prevPlayerHp_) {
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kHeal);
	}
	prevPlayerHp_ = hp;

	const float dt = 1.0f / 60.0f;
	damageFlashTimer_ = (std::max)(damageFlashTimer_ - dt, 0.0f);
	lowHpPulse_ += dt;

	const float ratio = damageFlashTimer_ / kDamageFlashTime; // 1 → 0
	// 画面全体の赤は一瞬だけ(強すぎて見づらくならないように)
	damageFlash_->SetColor({1.0f, 0.1f, 0.1f, 0.28f * ratio * ratio});

	// フチの赤: ダメージ直後は強く、HPが残り1〜2のあいだは常にうっすら点滅
	float edge = 0.9f * ratio;
	const bool lowHp = hp > 0 && hp <= (std::max)(1, player_->GetMaxHP() / 3);
	if (lowHp) {
		edge = (std::max)(edge, 0.3f + 0.2f * std::sin(lowHpPulse_ * 4.0f));
	}
	damageVignette_->SetColor({1.0f, 1.0f, 1.0f, std::clamp(edge, 0.0f, 1.0f)});
}

void GameScene::DrawDamageEffect() {
	Sprite::PreDraw();
	damageVignette_->Draw();
	damageFlash_->Draw();
	Sprite::PostDraw();
}

void GameScene::AddCameraShake(float power, float duration) {
	// いま揺れている最中なら、強いほうを優先する
	const float remaining = shakeDuration_ > 0.0f ? shakePower_ * (shakeTimer_ / shakeDuration_) : 0.0f;
	if (power >= remaining) {
		shakePower_ = power;
		shakeDuration_ = duration;
		shakeTimer_ = duration;
	}
}

void GameScene::ApplyCameraShake() {
	if (shakeTimer_ <= 0.0f) {
		return;
	}
	shakeTimer_ -= 1.0f / 60.0f;

	static std::mt19937 rng{std::random_device{}()};
	std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
	const float strength = shakePower_ * (std::max)(shakeTimer_, 0.0f) / shakeDuration_;

	// ビュー行列の平行移動を動かすと、画面全体が横・縦にずれる
	camera_.matView.m[3][0] += dist(rng) * strength;
	camera_.matView.m[3][1] += dist(rng) * strength;
}

// =========================================================
// 敵の出現
// =========================================================
void GameScene::SpawnEnemy(const WaveManager::Spawn& spawn) {
	static std::mt19937 rng{std::random_device{}()};
	std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * std::numbers::pi_v<float>);
	float angle = angleDist(rng);

	Vector3 playerPos = player_->GetWorldPosition();
	Vector3 position = {playerPos.x + std::sin(angle) * kSpawnRadius, 0.0f, playerPos.z + std::cos(angle) * kSpawnRadius};

	// 種類に合わせたモデルを選ぶ(ミニオレは、ふつうのモデルを小さくして使う)
	Model* model = modelEnemy_;
	if (spawn.type == Enemy::Type::kTank) {
		model = modelEnemyTank_;
	} else if (spawn.type == Enemy::Type::kRusher) {
		model = modelEnemyRush_;
	}

	Enemy* enemy = new Enemy();
	enemy->Initialize(model, &camera_, position, spawn.type, spawn.hpScale, spawn.speedScale);
	enemy->SetGameScene(this);
	enemies_.push_back(enemy);
}

// =========================================================
// ボス
// =========================================================
void GameScene::SpawnBoss() {
	static std::mt19937 rng{std::random_device{}()};
	std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * std::numbers::pi_v<float>);
	float angle = angleDist(rng);

	Vector3 playerPos = player_->GetWorldPosition();
	Vector3 position = {playerPos.x + std::sin(angle) * kBossSpawnRadius, 0.0f, playerPos.z + std::cos(angle) * kBossSpawnRadius};

	// 何体目のボスかに合わせてHPを増やす
	bossIndex_ = waveManager_.GetBossIndex();
	const int maxHp = kBossBaseHp + kBossHpStep * (bossIndex_ - 1);

	bossEnemy_ = new BossEnemy();
	bossEnemy_->Initialize(modelBoss_, &camera_, position, maxHp);
	bossEnemy_->SetEffectModels(modelBossBullet_, modelTelegraphCircle_, modelTelegraphLine_);
	SoundManager::GetInstance()->PlayBGM(SoundManager::BGM::kBoss, 0.4f);
	bossEnemy_->SetGameScene(this);
}

// =========================================================
// スコア・リザルト
// =========================================================
void GameScene::AddKillScore(int basePoints) {
	// ウェーブが進むほど、1体あたりの点数が10%ずつ増える
	const float multiplier = 1.0f + 0.1f * static_cast<float>(waveManager_.GetWave() - 1);
	score_ += static_cast<int>(std::lround(static_cast<float>(basePoints) * multiplier));
}

void GameScene::StartResult() {
	// 新記録ならベストスコアを保存する
	const bool newRecord = score_ > bestScore_;
	if (newRecord) {
		bestScore_ = score_;
		SaveBestScore(bestScore_);
	}

	// 休憩中に倒れたときは、まだ始まっていない次のウェーブではなく、直前のウェーブを表示する
	int reachedWave = waveManager_.GetWave();
	if (waveManager_.IsIntermission() && reachedWave > 1) {
		--reachedWave;
	}

	hud_.StartResult(playTime_, reachedWave, score_, bestScore_, newRecord);
	SoundManager::GetInstance()->PlayBGM(SoundManager::BGM::kResult, 0.5f);
	if (newRecord) {
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kNewRecord);
	}
	showResult_ = true;
	phase_ = Phase::kResult;
}

// =========================================================
// ウェーブ表示(Sprite)
// =========================================================
void GameScene::InitializeWaveUI() {
	// 画像は Resources/ui/ に置く
	texWaveLabel_ = TextureManager::Load("ui/wave_label.png");
	texBossWarn_ = TextureManager::Load("ui/boss_warning.png");
	for (int i = 0; i < 10; ++i) {
		texDigits_[i] = TextureManager::Load("ui/digit" + std::to_string(i) + ".png");
	}
}

void GameScene::StartWaveBanner() {
	// 前のウェーブのスプライトを片付ける
	for (Sprite* sprite : waveBanner_) {
		delete sprite;
	}
	waveBanner_.clear();
	for (Sprite* sprite : waveHud_) {
		delete sprite;
	}
	waveHud_.clear();

	const int wave = (std::min)(waveManager_.GetWave(), 99);
	const int digitCount = (wave >= 10) ? 2 : 1;
	const int digits[2] = {wave / 10, wave % 10};

	// 「WAVE」と数字を横に並べて、全体が centerX を中心にくるようにする
	auto build = [&](std::vector<Sprite*>& out, float centerX, float y, float scale, float alpha) {
		const Vector2 center = {0.5f, 0.5f};
		const Vector4 color = {1.0f, 1.0f, 1.0f, alpha};
		const float total = (kWaveLabelWidth + kWaveGap + kWaveDigitWidth * static_cast<float>(digitCount)) * scale;
		float x = centerX - total * 0.5f;

		Sprite* label = Sprite::Create(texWaveLabel_, {x + kWaveLabelWidth * scale * 0.5f, y}, color, center);
		label->SetSize({kWaveLabelWidth * scale, kWaveImageHeight * scale});
		out.push_back(label);
		x += (kWaveLabelWidth + kWaveGap) * scale;

		for (int i = 2 - digitCount; i < 2; ++i) {
			Sprite* digit = Sprite::Create(texDigits_[digits[i]], {x + kWaveDigitWidth * scale * 0.5f, y}, color, center);
			digit->SetSize({kWaveDigitWidth * scale, kWaveImageHeight * scale});
			out.push_back(digit);
			x += kWaveDigitWidth * scale;
		}
	};

	build(waveBanner_, kScreenWidth * 0.5f, kBannerY, 1.0f, 0.0f); // 最初は透明(フェードインさせる)
	build(waveHud_, kScreenWidth * 0.5f, kHudY, kHudScale, 0.9f);

	// ボスのウェーブは「BOSS WAVE!」も表示する(WAVEの文字と同じようにフェードする)
	const bool isBossWave = WaveManager::IsBossWave(waveManager_.GetWave());
	SoundManager::GetInstance()->PlaySE(isBossWave ? SoundManager::SE::kBossWarning : SoundManager::SE::kWaveStart);
	if (isBossWave) {
		Sprite* warning = Sprite::Create(texBossWarn_, {kScreenWidth * 0.5f, kBossWarnY}, {1.0f, 1.0f, 1.0f, 0.0f}, {0.5f, 0.5f});
		warning->SetSize({kBossWarnWidth, kBossWarnHeight});
		waveBanner_.push_back(warning);
	}

	bannerTimer_ = 0.0f;
}

void GameScene::UpdateWaveUI() {
	if (bannerTimer_ < 0.0f) {
		return;
	}

	bannerTimer_ += 1.0f / 60.0f;

	// フェードイン(0.3秒) → 表示 → フェードアウト(0.5秒)
	float alpha = 1.0f;
	if (bannerTimer_ < 0.3f) {
		alpha = bannerTimer_ / 0.3f;
	} else if (bannerTimer_ > kBannerTime - 0.5f) {
		alpha = std::clamp((kBannerTime - bannerTimer_) / 0.5f, 0.0f, 1.0f);
	}
	for (Sprite* sprite : waveBanner_) {
		sprite->SetColor({1.0f, 1.0f, 1.0f, alpha});
	}

	if (bannerTimer_ >= kBannerTime) {
		bannerTimer_ = -1.0f;
	}
}

void GameScene::DrawWaveUI() {
	Sprite::PreDraw();

	for (Sprite* sprite : waveHud_) {
		sprite->Draw();
	}
	if (bannerTimer_ >= 0.0f) {
		for (Sprite* sprite : waveBanner_) {
			sprite->Draw();
		}
	}

	Sprite::PostDraw();
}

// =========================================================
// レベルアップ
// =========================================================
void GameScene::StartLevelUp() {
	SoundManager::GetInstance()->PlaySE(SoundManager::SE::kLevelUp);
	phase_ = Phase::kLevelUp;
	killCount_ = 0;
	++playerLevel_;
	nextLevelKills_ = 5 + playerLevel_ * 3;
	choices_.clear();

	// 所持武器の強化と、未所持かどうかの確認
	bool hasPeel = false;
	for (auto& weapon : player_->GetWeapons()) {
		Weapon* w = weapon.get();

		uint32_t texture = 0;
		if (dynamic_cast<ProjectileWeapon*>(w)) {
			texture = texUpBoomerang_;
		} else if (dynamic_cast<OrbitWeapon*>(w)) {
			texture = texUpPeel_;
			hasPeel = true;
		}

		if (!w->IsMaxLevel()) {
			choices_.push_back({std::string(w->GetName()) + " 強化", [w] { w->LevelUp(); }, texture, w->GetLevel() + 1});
		}
	}

	// 未所持の武器を習得
	if (!hasPeel) {
		choices_.push_back({"バナナの皮 習得", [this] { player_->AddWeapon(std::make_unique<OrbitWeapon>(modelBananaPeel_, &camera_)); }, texNewPeel_, 1});
	}

	// 常に選べる選択肢
	choices_.push_back({"HP回復", [this] { player_->Heal(2); }, texHeal_, 0});

	// ランダムに並べ替えて、先頭の3つだけを提示する
	static std::mt19937 rng{std::random_device{}()};
	std::shuffle(choices_.begin(), choices_.end(), rng);
	if (choices_.size() > 3) {
		choices_.erase(choices_.begin() + 3, choices_.end());
	}

	// 選択肢ごとの名前スプライトを作る
	selectedChoice_ = 0;
	levelUpTimer_ = 0.0f;
	for (size_t i = 0; i < uiNames_.size(); ++i) {
		delete uiNames_[i];
		uiNames_[i] = nullptr;
		if (i < choices_.size()) {
			uiNames_[i] = Sprite::Create(choices_[i].nameTexture, {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, {0.5f, 0.5f});
		}
	}
}

// =========================================================
// レベルアップ画面(Sprite)
// =========================================================
void GameScene::InitializeLevelUpUI() {
	// 画像は Resources/ui/ に置く
	texWhite_ = TextureManager::Load("ui/white.png");
	texTitle_ = TextureManager::Load("ui/title.png");
	texHint_ = TextureManager::Load("ui/hint.png");
	texCard_ = TextureManager::Load("ui/card.png");
	texCursor_ = TextureManager::Load("ui/cursor.png");
	texPip_ = TextureManager::Load("ui/pip.png");
	texKeys_[0] = TextureManager::Load("ui/key1.png");
	texKeys_[1] = TextureManager::Load("ui/key2.png");
	texKeys_[2] = TextureManager::Load("ui/key3.png");
	texUpBoomerang_ = TextureManager::Load("ui/label_up_boomerang.png");
	texUpPeel_ = TextureManager::Load("ui/label_up_peel.png");
	texNewPeel_ = TextureManager::Load("ui/label_new_peel.png");
	texHeal_ = TextureManager::Load("ui/label_heal.png");

	const Vector4 white = {1.0f, 1.0f, 1.0f, 1.0f};
	const Vector2 center = {0.5f, 0.5f}; // 画像の中心を基準にする

	uiOverlay_ = Sprite::Create(texWhite_, {kScreenWidth * 0.5f, kScreenHeight * 0.5f}, {0.0f, 0.0f, 0.0f, 0.0f}, center);
	uiOverlay_->SetSize({kScreenWidth, kScreenHeight});
	uiTitle_ = Sprite::Create(texTitle_, {kScreenWidth * 0.5f, kTitleY}, white, center);
	uiHint_ = Sprite::Create(texHint_, {kScreenWidth * 0.5f, kHintY}, white, center);
	uiCursor_ = Sprite::Create(texCursor_, {0.0f, 0.0f}, white, center);

	for (size_t i = 0; i < uiCards_.size(); ++i) {
		uiCards_[i] = Sprite::Create(texCard_, {0.0f, 0.0f}, white, center);
		uiKeys_[i] = Sprite::Create(texKeys_[i], {0.0f, 0.0f}, white, center);
		for (size_t j = 0; j < uiPips_[i].size(); ++j) {
			uiPips_[i][j] = Sprite::Create(texPip_, {0.0f, 0.0f}, white, center);
		}
	}
}

void GameScene::CloseLevelUp() {
	for (Sprite*& name : uiNames_) {
		delete name;
		name = nullptr;
	}
	choices_.clear();
	phase_ = Phase::kPlay;
}

void GameScene::UpdateLevelUpUI() {
	const int count = static_cast<int>(choices_.size());
	if (count == 0) {
		CloseLevelUp();
		return;
	}

	levelUpTimer_ += 1.0f / 60.0f;

	Input* input = Input::GetInstance();

	// カーソルの移動(← → または A D)
	if (input->TriggerKey(DIK_LEFT) || input->TriggerKey(DIK_A)) {
		selectedChoice_ = (selectedChoice_ + count - 1) % count;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kSelect);
	}
	if (input->TriggerKey(DIK_RIGHT) || input->TriggerKey(DIK_D)) {
		selectedChoice_ = (selectedChoice_ + 1) % count;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kSelect);
	}

	// 決定: 数字キーで直接選ぶ
	const uint8_t numberKeys[3] = {DIK_1, DIK_2, DIK_3};
	for (int i = 0; i < count && i < 3; ++i) {
		if (input->TriggerKey(numberKeys[i])) {
			SoundManager::GetInstance()->PlaySE(SoundManager::SE::kDecide);
			choices_[i].apply();
			CloseLevelUp();
			return;
		}
	}
	// 決定: スペースキーまたはEnterで、カーソルのある選択肢を選ぶ
	if (input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN)) {
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kDecide);
		choices_[selectedChoice_].apply();
		CloseLevelUp();
		return;
	}

	// ---- 見た目の更新 ----
	// 画面が開く演出(暗くなりながらカードが少し大きくなる)
	float t = std::clamp(levelUpTimer_ / kLevelUpIntroTime, 0.0f, 1.0f);
	float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	float popScale = std::lerp(0.85f, 1.0f, ease);

	uiOverlay_->SetColor({0.0f, 0.0f, 0.0f, 0.6f * ease});

	const Vector4 selectedColor = {1.0f, 1.0f, 1.0f, 1.0f};
	const Vector4 dimColor = {0.82f, 0.82f, 0.82f, 1.0f};

	for (int i = 0; i < count && i < 3; ++i) {
		const float cx = kScreenWidth * 0.5f + (static_cast<float>(i) - (count - 1) * 0.5f) * kCardGap;
		const bool isSelected = (i == selectedChoice_);
		const float s = popScale * (isSelected ? kSelectedScale : 1.0f);
		const Vector4& color = isSelected ? selectedColor : dimColor;

		// 選択中の枠(点滅する)
		if (isSelected) {
			uiCursor_->SetPosition({cx, kCardCenterY});
			uiCursor_->SetSize({kCursorWidth * s, kCursorHeight * s});
			uiCursor_->SetColor({1.0f, 1.0f, 1.0f, 0.75f + 0.25f * std::sin(levelUpTimer_ * 8.0f)});
		}

		uiCards_[i]->SetPosition({cx, kCardCenterY});
		uiCards_[i]->SetSize({kCardWidth * s, kCardHeight * s});
		uiCards_[i]->SetColor(color);

		if (uiNames_[i]) {
			uiNames_[i]->SetPosition({cx, kCardCenterY + kLabelOffsetY * s});
			uiNames_[i]->SetSize({kLabelWidth * s, kLabelHeight * s});
			uiNames_[i]->SetColor(color);
		}

		uiKeys_[i]->SetPosition({cx + kKeyOffsetX * s, kCardCenterY + kKeyOffsetY * s});
		uiKeys_[i]->SetSize({kKeySize * s, kKeySize * s});

		// レベルの丸(今までのレベルは黄色、今回上がる分はオレンジ、まだの分は灰色)
		const int level = choices_[i].level;
		for (int j = 0; j < Weapon::kMaxLevel; ++j) {
			Vector4 pipColor = {0.75f, 0.72f, 0.65f, 1.0f};
			if (j < level - 1) {
				pipColor = {1.0f, 0.85f, 0.23f, 1.0f};
			} else if (j == level - 1) {
				pipColor = {1.0f, 0.55f, 0.1f, 1.0f};
			}
			const float px = cx + (static_cast<float>(j) - (Weapon::kMaxLevel - 1) * 0.5f) * kPipSpacing * s;
			uiPips_[i][j]->SetPosition({px, kCardCenterY + kPipOffsetY * s});
			uiPips_[i][j]->SetSize({kPipSize * s, kPipSize * s});
			uiPips_[i][j]->SetColor(pipColor);
		}
	}
}

void GameScene::DrawLevelUpUI() {
	const int count = static_cast<int>(choices_.size());

	Sprite::PreDraw();

	uiOverlay_->Draw();

	if (count > 0) {
		uiCursor_->Draw();
	}
	for (int i = 0; i < count && i < 3; ++i) {
		uiCards_[i]->Draw();
	}
	for (int i = 0; i < count && i < 3; ++i) {
		if (uiNames_[i]) {
			uiNames_[i]->Draw();
		}
		uiKeys_[i]->Draw();
		if (choices_[i].level > 0) {
			for (int j = 0; j < Weapon::kMaxLevel; ++j) {
				uiPips_[i][j]->Draw();
			}
		}
	}

	uiTitle_->Draw();
	uiHint_->Draw();

	Sprite::PostDraw();
}

template<typename T1, typename T2> bool IsCollisionAABBGeneric(const T1& aabb1, const T2& aabb2) {
	if (aabb1.max.x < aabb2.min.x || aabb2.max.x < aabb1.min.x)
		return false;
	if (aabb1.max.y < aabb2.min.y || aabb2.max.y < aabb1.min.y)
		return false;
	if (aabb1.max.z < aabb2.min.z || aabb2.max.z < aabb1.min.z)
		return false;
	return true;
}

void GameScene::ChangePhase() {
	switch (phase_) {
	case GameScene::Phase::kPlay: {
		phase_ = Phase::kDeath;
		SoundManager::GetInstance()->StopBGM(0.2f);
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kGameOver);
		const Vector3 deathParticlesPosition = player_->GetWorldPosition();
		deathParticles_->Initialize(modelDeathParticles_, &camera_, deathParticlesPosition);
		break;
	}
	case GameScene::Phase::kDeath:
		if (deathParticles_ && deathParticles_->IsFinished()) {
			StartResult();
		}
		break;
	default:
		break;
	}
}

void GameScene::CheckAllColisions() {
	Player::AABB aabb1 = player_->GetAABB();

	for (Enemy* enemy : enemies_) {
		// 死亡演出に入る敵は接触ダメージを与えない
		if (!enemy->CanBeHit())
			continue;

		Enemy::AABB aabb2 = enemy->GetAABB();

		if (IsCollisionAABBGeneric(aabb1, aabb2)) {
			player_->OnCollision(enemy);
			enemy->OnCollision(player_);

			if (player_->IsDead()) {
				ChangePhase();
				return;
			}
		}
	}

	if (bossEnemy_ && bossEnemy_->CanBeHit()) {
		BossEnemy::AABB bossAABB = bossEnemy_->GetAABB();

		if (IsCollisionAABBGeneric(aabb1, bossAABB)) {
			bossEnemy_->OnCollision(player_);

			if (player_->IsDead()) {
				ChangePhase();
			}
		}
	}
}

GameScene::~GameScene() {
	delete fade_;
	delete damageFlash_;
	delete damageVignette_;

	// レベルアップ画面のスプライト
	delete uiOverlay_;
	delete uiTitle_;
	delete uiHint_;
	delete uiCursor_;
	for (size_t i = 0; i < uiCards_.size(); ++i) {
		delete uiCards_[i];
		delete uiKeys_[i];
		delete uiNames_[i];
		for (Sprite* pip : uiPips_[i]) {
			delete pip;
		}
	}

	delete player_;
	delete cameraController_;
	delete debugCamera_;
	delete skydome_;
	delete modelSkydome_;
	delete modelPlayer_;
	delete modelPlayerAttack_;
	delete modelEnemy_;
	delete modelBoss_;
	delete bossEnemy_;
	delete modelDeathParticles_;
	delete deathParticles_;
	delete modelHitEffect_;
	delete modelBananaShot_;
	delete modelBananaPeel_;
	delete modelEnemyTank_;
	delete modelEnemyRush_;

	// ウェーブ表示のスプライト
	for (Sprite* sprite : waveBanner_) {
		delete sprite;
	}
	for (Sprite* sprite : waveHud_) {
		delete sprite;
	}

	for (Enemy* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();

	for (HitEffect* hitEffect : hitEffects_) {
		delete hitEffect;
	}
	hitEffects_.clear();
}
