#include "GameScene.h"

using namespace KamataEngine;

namespace {
const float kFadeDuration = 1.0f;
}

void GameScene::Initialize() {
	// --- モデルの読み込み ---
	modelPlayer_ = Model::CreateFromOBJ("player", true);
	modelPlayerAttack_ = Model::CreateFromOBJ("hit_effect", true);
	modelSkydome_ = Model::CreateFromOBJ("skydome", true);
	modelEnemy_ = Model::CreateFromOBJ("enemy", true);
	modelBoss_ = Model::CreateFromOBJ("enemy", true);
	modelDeathParticles_ = Model::CreateFromOBJ("deathParticle", true);
	modelHitEffect_ = Model::CreateFromOBJ("particle", true);

	// --- カメラの初期化 ---
	camera_.Initialize();

	// エフェクトの静的メンバ初期化
	HitEffect::SetModel(modelHitEffect_);
	HitEffect::SetCamera(&camera_);

	// プレイヤーの生成と初期化（座標を原点周辺に固定）
	player_ = new Player();
	player_->Initialize(modelPlayer_, modelPlayerAttack_, &camera_, {0.0f, 0.0f, 0.0f});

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

	// --- 敵の設定（マップチップからX, Z座標への直接配置に変更） ---
	for (int32_t i = 0; i < 3; ++i) {
		Enemy* newEnemy = new Enemy();
		Vector3 enemyPosition = {10.0f + i * 5.0f, 0.0f, 15.0f};
		newEnemy->Initialize(modelEnemy_, &camera_, enemyPosition);
		newEnemy->SetGameScene(this);
		enemies_.push_back(newEnemy);
	}

	// --- ボス敵の設定 ---
	bossEnemy_ = new BossEnemy();
	bossEnemy_->Initialize(modelBoss_, &camera_, {0.0f, 0.0f, 30.0f});
	bossEnemy_->SetGameScene(this);

	// --- パーティクルの設定 ---
	deathParticles_ = new DeathParticles;
	deathParticles_->Initialize(modelDeathParticles_, &camera_, {0.0f, 0.0f, 0.0f});

	// --- フェードの初期化と開始 ---
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, kFadeDuration);

	phase_ = Phase::kFadeIn;
	finished_ = false;
}

void GameScene::Update() {
	if (fade_) {
		fade_->Update();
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

		enemies_.remove_if([](Enemy* enemy) {
			if (enemy->IsDead()) {
				delete enemy;
				return true;
			}
			return false;
		});

		if (bossEnemy_ && bossEnemy_->IsDead()) {
			delete bossEnemy_;
			bossEnemy_ = nullptr;
		}

		if (!isDebugCameraActive_) {
			cameraController_->Update();
			camera_.matView = cameraController_->GetCamera().matView;
			camera_.matProjection = cameraController_->GetCamera().matProjection;
			camera_.TransferMatrix();
		}

		CheckAllColisions();
		break;

	case GameScene::Phase::kDeath:
		if (modelDeathParticles_) {
			deathParticles_->Update();
		}
		ChangePhase();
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
	if (phase_ == Phase::kPlay || phase_ == Phase::kFadeIn || phase_ == Phase::kDeath) {
		player_->Draw();
	}

	skydome_->Draw();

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

	if (fade_) {
		fade_->Draw();
	}
}

void GameScene::CreateHitEffect(const Vector3& position) {
	HitEffect* newHitEffect = HitEffect::Create(position);
	hitEffects_.push_back(newHitEffect);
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
		const Vector3 deathParticlesPosition = player_->GetWorldPosition();
		deathParticles_->Initialize(modelDeathParticles_, &camera_, deathParticlesPosition);
		break;
	}
	case GameScene::Phase::kDeath:
		if (deathParticles_ && deathParticles_->IsFinished()) {
			if (fade_) {
				fade_->Start(Fade::Status::FadeOut, kFadeDuration);
			}
			phase_ = Phase::kFadeOut;
		}
		break;
	default:
		break;
	}
}

void GameScene::CheckAllColisions() {
	Player::AABB aabb1 = player_->GetAABB();

	for (Enemy* enemy : enemies_) {
		if (enemy->IsCollisionDisabled())
			continue;

		Enemy::AABB aabb2 = enemy->GetAABB();

		if (IsCollisionAABBGeneric(aabb1, aabb2)) {
			player_->OnCollision(enemy);
			enemy->OnCollision(player_);

			if (player_->IsDead()) {
				ChangePhase();
			}
		}
	}

	if (bossEnemy_ && !bossEnemy_->IsCollisionDisabled()) {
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

	for (Enemy* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();

	for (HitEffect* hitEffect : hitEffects_) {
		delete hitEffect;
	}
	hitEffects_.clear();
}