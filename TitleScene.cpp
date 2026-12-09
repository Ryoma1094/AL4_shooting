#include "TitleScene.h"
#include "MyMatrix4x4.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

namespace {
const float kFadeDuration = 0.5f;
const float kDt = 1.0f / 60.0f;
const float kPi = std::numbers::pi_v<float>;

// ---------------- 見た目の調整用 ----------------
const float kLogoScale = 1.0f;          // ロゴの大きさ
const float kLogoBaseY = 3.5f;          // ロゴの高さ
const float kOutlineSize = 0.12f;       // ロゴのふちどりの太さ(0にすると、ふちどりが見えなくなる)
const float kGroundY = -5.0f;           // プレイヤーと敵の足元の高さ
const float kPlayerScale = 2.0f;        // プレイヤーの大きさ
const float kEnemyStartX = 17.0f;       // 敵の出現位置(画面の外)
const float kEnemyEndX = 4.5f;          // 敵がここまで近づいたら消える
const float kEnemyMarchTime = 4.0f;     // 画面の端から中央まで歩く時間(秒)
const bool kUsePressSpaceModel = false; // 「PRESS SPACE」のモデルを用意したら true に
// ------------------------------------------------

// ---------------- 背景の配置 ----------------
const float kFloorY = kGroundY - 1.0f; // 地面の高さ(キャラクターの足元)

struct TreeLayout {
	float x, z, scale, yaw;
};
const TreeLayout kTrees[8] = {
    {-22.0f, 12.0f, 1.7f, 0.3f},
    {24.0f,  16.0f, 1.5f, 2.0f},
    {-36.0f, 30.0f, 2.0f, 4.0f},
    {38.0f,  36.0f, 2.2f, 1.0f},
    {-14.0f, 48.0f, 1.8f, 5.0f},
    {17.0f,  56.0f, 1.9f, 3.0f},
    {-50.0f, 70.0f, 2.4f, 2.2f},
    {52.0f,  78.0f, 2.4f, 0.7f},
};
struct HillLayout {
	float x, z, width, height;
};
const HillLayout kHills[3] = {
    {-55.0f, 150.0f, 70.0f,  20.0f},
    {50.0f,  175.0f, 80.0f,  26.0f},
    {0.0f,   215.0f, 110.0f, 34.0f}
};
struct CloudLayout {
	float x, y, z, scale, speed;
};
const CloudLayout kClouds[4] = {
    {-40.0f, 24.0f, 100.0f, 3.5f, 0.6f},
    {20.0f,  30.0f, 120.0f, 4.0f, 0.4f},
    {60.0f,  20.0f, 90.0f,  3.0f, 0.8f},
    {-5.0f,  36.0f, 160.0f, 5.0f, 0.3f}
};
const float kCloudWrapX = 110.0f; // この範囲を出たら反対側へ戻す
// ------------------------------------------------

// 敵ごとの出現タイミング(0〜1)。偶数番号は左側、奇数番号は右側から来る
const float kEnemyPhase[4] = {0.0f, 0.25f, 0.5f, 0.75f};
} // namespace

// デストラクタで動的確保したメモリを解放
TitleScene::~TitleScene() {
	delete fade_;
	delete modelTitle_;
	delete modelPressSpace_;
	delete modelPlayer_;
	delete modelEnemy_;
	delete modelSky_;
	delete modelGround_;
	delete modelTree_;
	delete modelHill_;
	delete modelCloud_;
}

void TitleScene::UpdateMatrix(WorldTransform& worldTransform) {
	worldTransform.matWorld_ = MakeAffineMatrix(worldTransform.scale_, worldTransform.rotation_, worldTransform.translation_);
	worldTransform.TransferMatrix();
}

void TitleScene::Initialize() {
	// 1. モデルの読み込み
	modelTitle_ = Model::CreateFromOBJ("titleFont", true); // 「オレ・バナナ」のロゴに差し替える
	modelPlayer_ = Model::CreateFromOBJ("banana", true);
	modelEnemy_ = Model::CreateFromOBJ("bananaOre", true);
	modelSky_ = Model::CreateFromOBJ("titleSky", true);
	modelGround_ = Model::CreateFromOBJ("ground", true);
	modelTree_ = Model::CreateFromOBJ("bananaTree", true);
	modelHill_ = Model::CreateFromOBJ("hill", true);
	modelCloud_ = Model::CreateFromOBJ("cloud", true);
	if (kUsePressSpaceModel) {
		modelPressSpace_ = Model::CreateFromOBJ("pressSpace", true);
	}

	// 2. トランスフォームの初期設定
	titleTransform_.Initialize();
	titleTransform_.translation_ = {0.0f, kLogoBaseY, 0.0f};
	titleTransform_.scale_ = {0.0f, 0.0f, 0.0f}; // 登場演出で大きくする

	for (WorldTransform& wt : outlineTransforms_) {
		wt.Initialize();
	}
	outlineColor_.Initialize();
	outlineColor_.SetColor({0.12f, 0.06f, 0.02f, 1.0f});

	pressSpaceTransform_.Initialize();
	pressSpaceTransform_.translation_ = {0.0f, -1.0f, 0.0f};

	playerTransform_.Initialize();
	playerTransform_.translation_ = {0.0f, kGroundY, 0.0f};
	playerTransform_.rotation_.y = kPi; // カメラの方を向く
	playerTransform_.scale_ = {kPlayerScale, kPlayerScale, kPlayerScale};

	for (WorldTransform& wt : enemyTransforms_) {
		wt.Initialize();
		wt.scale_ = {0.0f, 0.0f, 0.0f};
	}

	// 3. カメラの設定（ロゴから少し離れた位置にセット）
	camera_.Initialize();
	camera_.translation_ = {0.0f, 0.0f, -20.0f};
	camera_.farZ = 1000.0f; // スカイドームが切れないようにする
	camera_.UpdateMatrix();

	// 4. 背景(空・地面・バナナの木・丘・雲)
	skyTransform_.Initialize();
	skyTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	UpdateMatrix(skyTransform_);

	ground_.Initialize(modelGround_, &camera_, kFloorY);
	ground_.Update({0.0f, 0.0f, 60.0f}); // カメラの前方に広がるように置く

	for (int i = 0; i < kTreeCount; ++i) {
		WorldTransform& wt = treeTransforms_[static_cast<size_t>(i)];
		wt.Initialize();
		wt.translation_ = {kTrees[i].x, kFloorY, kTrees[i].z};
		wt.scale_ = {kTrees[i].scale, kTrees[i].scale, kTrees[i].scale};
		wt.rotation_.y = kTrees[i].yaw;
		UpdateMatrix(wt);
	}
	for (int i = 0; i < kHillCount; ++i) {
		WorldTransform& wt = hillTransforms_[static_cast<size_t>(i)];
		wt.Initialize();
		wt.translation_ = {kHills[i].x, kFloorY, kHills[i].z};
		wt.scale_ = {kHills[i].width, kHills[i].height, kHills[i].width * 0.5f};
		UpdateMatrix(wt);
	}
	for (int i = 0; i < kCloudCount; ++i) {
		WorldTransform& wt = cloudTransforms_[static_cast<size_t>(i)];
		wt.Initialize();
		wt.translation_ = {kClouds[i].x, kClouds[i].y, kClouds[i].z};
		wt.scale_ = {kClouds[i].scale, kClouds[i].scale, kClouds[i].scale};
		UpdateMatrix(wt);
	}

	// 5. 行列の転送・更新
	UpdateMatrix(titleTransform_);
	UpdateMatrix(pressSpaceTransform_);
	UpdateMatrix(playerTransform_);
	for (WorldTransform& wt : enemyTransforms_) {
		UpdateMatrix(wt);
	}

	// フェードの初期化と開始
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, kFadeDuration);

	// BGM(音の読み込みは最初の1回だけ)
	SoundManager::GetInstance()->Initialize();
	SoundManager::GetInstance()->PlayBGM(SoundManager::BGM::kTitle, 0.8f);

	// 初期フェーズ設定
	phase_ = Phase::kFadeIn;
	timer_ = 0.0f;

	// 終了フラグを初期化
	finished_ = false;
}

void TitleScene::Update() {
	timer_ += kDt;
	SoundManager::GetInstance()->Update(kDt);

	// フェードの更新
	if (fade_) {
		fade_->Update();
	}

	// 背景の更新: 雲がゆっくり流れ、木がそよ風でゆれる
	for (int i = 0; i < kCloudCount; ++i) {
		WorldTransform& wt = cloudTransforms_[static_cast<size_t>(i)];
		wt.translation_.x += kClouds[i].speed * kDt;
		if (wt.translation_.x > kCloudWrapX) {
			wt.translation_.x = -kCloudWrapX;
		}
		UpdateMatrix(wt);
	}
	for (int i = 0; i < kTreeCount; ++i) {
		WorldTransform& wt = treeTransforms_[static_cast<size_t>(i)];
		wt.rotation_.z = std::sin(timer_ * 1.2f + static_cast<float>(i)) * 0.03f;
		UpdateMatrix(wt);
	}

	// ---------------- ロゴ ----------------
	// 登場: 0.8秒かけてポンと大きくなり、その後はゆっくり脈打つ
	float introT = std::clamp(timer_ / 0.8f, 0.0f, 1.0f);
	float intro = 1.0f - std::pow(1.0f - introT, 3.0f);
	float pulse = 1.0f + std::sin(timer_ * 3.0f) * 0.03f;
	float logoScale = kLogoScale * intro * pulse;
	titleTransform_.scale_ = {logoScale, logoScale, logoScale};
	titleTransform_.translation_.y = kLogoBaseY + std::sin(timer_ * 2.0f) * 0.4f; // ふわふわ浮く
	titleTransform_.rotation_.z = std::sin(timer_ * 1.5f) * 0.05f;                // 左右にゆらゆら
	UpdateMatrix(titleTransform_);

	// ふちどり用の影ロゴ(ロゴと同じ動きで、上下左右に少しずらして、すこし奥に置く)
	{
		const float dx[kOutlineCount] = {kOutlineSize, -kOutlineSize, kOutlineSize, -kOutlineSize};
		const float dy[kOutlineCount] = {kOutlineSize, kOutlineSize, -kOutlineSize, -kOutlineSize};
		for (int i = 0; i < kOutlineCount; ++i) {
			WorldTransform& wt = outlineTransforms_[static_cast<size_t>(i)];
			wt.scale_ = titleTransform_.scale_;
			wt.rotation_ = titleTransform_.rotation_;
			wt.translation_ = {titleTransform_.translation_.x + dx[i], titleTransform_.translation_.y + dy[i], titleTransform_.translation_.z + 0.15f};
			UpdateMatrix(wt);
		}
	}

	// ---------------- PRESS SPACE ----------------
	float pressScale = 1.0f + std::sin(timer_ * 5.0f) * 0.05f;
	pressSpaceTransform_.scale_ = {pressScale, pressScale, pressScale};
	UpdateMatrix(pressSpaceTransform_);

	// ---------------- プレイヤー ----------------
	// その場で弾むように、伸び縮みしながら少し左右を向く
	float bounce = std::sin(timer_ * 6.0f);
	playerTransform_.scale_ = {kPlayerScale - 0.1f * bounce, kPlayerScale + 0.2f * bounce, kPlayerScale - 0.1f * bounce};
	playerTransform_.rotation_.y = kPi + std::sin(timer_ * 1.5f) * 0.4f;
	UpdateMatrix(playerTransform_);

	// ---------------- 敵 ----------------
	// 画面の左右から中央へ歩いてきて、近づくと縮んで消える。それを繰り返す
	for (int i = 0; i < kEnemyCount; ++i) {
		WorldTransform& wt = enemyTransforms_[i];

		float side = (i % 2 == 0) ? -1.0f : 1.0f;
		float p = std::fmod(timer_ / kEnemyMarchTime + kEnemyPhase[i], 1.0f);

		float x = side * std::lerp(kEnemyStartX, kEnemyEndX, p);
		float hop = std::abs(std::sin(timer_ * 8.0f + static_cast<float>(i))) * 0.3f;

		// 出てくるときと消えるときは小さくする
		float s = std::clamp((std::min)(p * 8.0f, (1.0f - p) * 8.0f), 0.0f, 1.0f);

		wt.translation_ = {x, kGroundY + hop, 0.0f};
		wt.rotation_.y = (side < 0.0f) ? kPi / 2.0f : -kPi / 2.0f; // 中央のプレイヤーの方へ向かって歩く
		wt.rotation_.x = std::sin(timer_ * 4.0f + static_cast<float>(i)) * 0.17f;
		wt.scale_ = {s, s, s};
		UpdateMatrix(wt);
	}

	// ---------------- フェーズごとの処理 ----------------
	switch (phase_) {
	case Phase::kFadeIn:
		// フェードインが終わったらメインフェーズへ
		if (fade_ && fade_->IsFinished()) {
			fade_->Stop();
			phase_ = Phase::kMain;
		}
		break;

	case Phase::kMain:
		// スペースキーが押されたらフェードアウト開始してフェードアウトフェーズへ
		if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
			SoundManager::GetInstance()->PlaySE(SoundManager::SE::kTitleStart);
			SoundManager::GetInstance()->StopBGM(0.6f);
			if (fade_) {
				fade_->Start(Fade::Status::FadeOut, kFadeDuration);
			}
			phase_ = Phase::kFadeOut;
		}
		break;

	case Phase::kFadeOut:
		// フェードアウトが終わったらタイトルシーン終了
		if (fade_ && fade_->IsFinished()) {
			finished_ = true;
		}
		break;
	}
}

void TitleScene::Draw() {
	// 描画前処理
	Model::PreDraw();

	// 背景(奥から順に: 空 → 雲 → 丘 → 地面 → 木)
	modelSky_->Draw(skyTransform_, camera_);
	for (WorldTransform& wt : cloudTransforms_) {
		modelCloud_->Draw(wt, camera_);
	}
	for (WorldTransform& wt : hillTransforms_) {
		modelHill_->Draw(wt, camera_);
	}
	ground_.DrawInBatch();
	for (WorldTransform& wt : treeTransforms_) {
		modelTree_->Draw(wt, camera_);
	}

	// ロゴ(先に黒いふちどりを描いて、その上に本体を重ねる)
	if (modelTitle_) {
		for (WorldTransform& wt : outlineTransforms_) {
			modelTitle_->Draw(wt, camera_, &outlineColor_);
		}
		modelTitle_->Draw(titleTransform_, camera_);
	}

	// プレイヤー
	modelPlayer_->Draw(playerTransform_, camera_);

	// 敵
	for (WorldTransform& wt : enemyTransforms_) {
		modelEnemy_->Draw(wt, camera_);
	}

	// PRESS SPACE(点滅。メインフェーズのときだけ表示)
	if (modelPressSpace_ && phase_ == Phase::kMain && std::fmod(timer_, 1.0f) < 0.65f) {
		modelPressSpace_->Draw(pressSpaceTransform_, camera_);
	}

	// 描画後処理
	Model::PostDraw();

	// フェードの描画
	if (fade_) {
		fade_->Draw();
	}
}