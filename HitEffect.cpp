#include "HitEffect.h"
#include "MyMatrix4x4.h"
#include <algorithm>
#include <cassert>
#include <numbers>
#include <random>

using namespace KamataEngine;

// 静的メンバ変数の実体
Model* HitEffect::model_ = nullptr;
Camera* HitEffect::camera_ = nullptr;

// インスタンス生成と初期化
HitEffect* HitEffect::Create(const Vector3& position) {
	HitEffect* instance = new HitEffect();
	assert(instance);
	instance->Initialize(position);
	return instance;
}

// 初期化
void HitEffect::Initialize(const Vector3& position) {
	// 状態とカウンタ・カラーの初期化
	state_ = State::kSpread;
	counter_ = 0;
	color_ = {1.0f, 1.0f, 1.0f, 1.0f};

	// 円形エフェクトのワールドトランスフォームが発生座標で初期化
	circleWorldTransform_.Initialize();
	circleWorldTransform_.translation_ = position;
	circleWorldTransform_.scale_ = {0.0f, 0.0f, 0.0f};

	// アフィン変換行列を計算してGPUに転送
	circleWorldTransform_.matWorld_ = MakeAffineMatrix(circleWorldTransform_.scale_, circleWorldTransform_.rotation_, circleWorldTransform_.translation_);
	circleWorldTransform_.TransferMatrix();

	// ---------------------------------------------------------
	// 乱数生成
	// ---------------------------------------------------------
	// 乱数生成エンジン
	std::random_device seedGenerator;
	// メルセンヌ・ツイスターエンジン(64bit版)
	std::mt19937_64 randomEngine;
	// メルセンヌ・ツイスターエンジンの初期化
	randomEngine.seed(seedGenerator());

	// 指定範囲の乱数生成器（浮動小数点数用）
	std::uniform_real_distribution<float> rotationDistribution(-std::numbers::pi_v<float>, std::numbers::pi_v<float>);

	// ---------------------------------------------------------
	// 楕円エフェクト初期化
	// ---------------------------------------------------------
	// 楕円エフェクト
	for (WorldTransform& worldTransform : ellipseWorldTransforms_) {
		worldTransform.Initialize();
		worldTransform.scale_ = {0.0f, 0.0f, 1.0f};
		worldTransform.rotation_ = {0.0f, 0.0f, rotationDistribution(randomEngine)};
		// 楕円エフェクトのトランスレーションを発生座標で初期化
		worldTransform.translation_ = position;

		// アフィン変換行列を計算してGPUに転送
		worldTransform.matWorld_ = MakeAffineMatrix(worldTransform.scale_, worldTransform.rotation_, worldTransform.translation_);
		worldTransform.TransferMatrix();
	}
}

// 更新
void HitEffect::Update() {
	// デス状態の場合は更新しない
	if (state_ == State::kDeath) {
		return;
	}

	// ---------------------------------------------------------
	// 状態切り替え機構および処理
	// ---------------------------------------------------------
	switch (state_) {
	case State::kSpread: {
		// カウンタの加算
		counter_++;

		// 進捗率（0.0f ～ 1.0f）
		float t = static_cast<float>(counter_) / static_cast<float>(kSpreadDuration);
		t = std::clamp(t, 0.0f, 1.0f);

		// スプレッド中はスケーリングを変化（イージング: Ease Out）
		float easeT = 1.0f - (1.0f - t) * (1.0f - t);

		// 円形のスケール変化
		float circleScale = 1.5f * easeT;
		circleWorldTransform_.scale_ = {circleScale, circleScale, circleScale};

		// 楕円のスケール変化
		for (WorldTransform& worldTransform : ellipseWorldTransforms_) {
			worldTransform.scale_ = {kEllipseWidth * easeT, kEllipseLength * easeT, 1.0f};
		}

		// 指定カウントに達したらフェード状態へ移動
		if (counter_ >= kSpreadDuration) {
			state_ = State::kFade;
			counter_ = 0; // カウンタリセット
		}
		break;
	}

	case State::kFade: {
		// カウンタの加算
		counter_++;

		// 進捗率（0.0f ～ 1.0f）
		float t = static_cast<float>(counter_) / static_cast<float>(kFadeDuration);
		t = std::clamp(t, 0.0f, 1.0f);

		// フェード中はアルファ値を変化（イージング）
		color_.w = 1.0f - t;

		// 指定カウントに達したらデス状態へ移動
		if (counter_ >= kFadeDuration) {
			state_ = State::kDeath;
		}
		break;
	}

	case State::kDeath:
		break;
	}

	// 行列の再計算とGPU転送
	circleWorldTransform_.matWorld_ = MakeAffineMatrix(circleWorldTransform_.scale_, circleWorldTransform_.rotation_, circleWorldTransform_.translation_);
	circleWorldTransform_.TransferMatrix();

	for (WorldTransform& worldTransform : ellipseWorldTransforms_) {
		worldTransform.matWorld_ = MakeAffineMatrix(worldTransform.scale_, worldTransform.rotation_, worldTransform.translation_);
		worldTransform.TransferMatrix();
	}
}

// 描画
void HitEffect::Draw() {
	// デス状態の場合は描画しない
	if (state_ == State::kDeath) {
		return;
	}

	if (model_ && camera_) {
		Model::PreDraw();

		// 円形エフェクトの描画
		model_->Draw(circleWorldTransform_, *camera_);

		// 楕円形エフェクトの描画（範囲for文）
		for (const WorldTransform& worldTransform : ellipseWorldTransforms_) {
			model_->Draw(worldTransform, *camera_);
		}

		Model::PostDraw();
	}
}