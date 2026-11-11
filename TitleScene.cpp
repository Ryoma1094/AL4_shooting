#include "TitleScene.h"

using namespace KamataEngine;

// フェード時間の定数定義（1秒間）
namespace {
const float kFadeDuration = 0.5f;
}

// デストラクタで動的確保したメモリを解放
TitleScene::~TitleScene() {
	delete fade_;
	delete modelTitle_;
}

void TitleScene::Initialize() {
	// 1. モデルの読み込み
	modelTitle_ = Model::CreateFromOBJ("titleFont", true);

	// 2. トランスフォーム（タイトルモデル）の設定
	titleTransform_.Initialize();

	// 大きすぎる場合は縮小（例: 0.1倍）
	titleTransform_.scale_ = {1.0f, 1.0f, 1.0f};

	// 位置の調整
	titleTransform_.translation_ = {0.0f, 0.0f, 0.0f};

	// 3. カメラの設定（モデルから少し離れた位置にセット）
	camera_.Initialize();
	camera_.translation_ = {0.0f, 0.0f, -20.0f}; // -Z方向にカメラを引き後ろから見る

	// 4. 行列の転送・更新（KamataEngineで描画する前に必要）
	titleTransform_.TransferMatrix();
	camera_.UpdateMatrix();

	// フェードの初期化と開始
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, kFadeDuration);

	// 初期フェーズ設定
	phase_ = Phase::kFadeIn;

	// 終了フラグを初期化
	finished_ = false;
}

void TitleScene::Update() {
	// フェードの更新
	if (fade_) {
		fade_->Update();
	}

	// フェーズごとの更新処理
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

	// タイトルロゴの描画
	if (modelTitle_) {
		modelTitle_->Draw(titleTransform_, camera_);
	}

	// 描画後処理
	Model::PostDraw();

	// フェードの描画
	if (fade_) {
		fade_->Draw();
	}
}