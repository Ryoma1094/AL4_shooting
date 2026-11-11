#pragma once
#include "KamataEngine.h"
#include <array>
#define _USE_MATH_DEFINES
#include <cmath>
#include <math.h>
class DeathParticles {
public:
	// 初期化
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);

	// 更新
	void Update();

	// 描画
	void Draw();
	bool IsFinished() const { return isFinished_; }

private:
	// パーティクルの個数
	static inline const uint32_t kNumParticles = 8;

	std::array<KamataEngine::WorldTransform, kNumParticles> worldTransforms_;

	// カメラとモデルのポインタをメンバ変数として保持
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Model* model_ = nullptr;

	// 存続時間
	static inline const float kDuraction = 0.8f;
	// 移動の速さ
	static inline const float kSpeed = 0.5;
	// 分割した1個分の角度
	static inline const float kAngleUnit = (static_cast<float>(M_PI) * 2.0f) / kNumParticles;
	// 終了フラグ
	bool isFinished_ = false;
	// 経過時間カウント
	float counter_ = 0.0f;
	// 色変更オブジェクト
	KamataEngine::ObjectColor objectColor_;
	// 色の数値
	KamataEngine::Vector4 color_;
};