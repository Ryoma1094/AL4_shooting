#pragma once
#include "KamataEngine.h"

class Player;

class CameraController {
public:
	void Initialize(KamataEngine::Camera* camera);
	void Update();
	void Reset();

	void SetTarget(Player* target) { target_ = target; }
	KamataEngine::Camera& GetCamera() { return *camera_; }

	// 追従対象とカメラの座標の差（オフセット）
	KamataEngine::Vector3 targetOffset_ = {0.0f, 15.0f, -15.0f};

private:
	Player* target_ = nullptr;
	// カメラ
	KamataEngine::Camera* camera_ = nullptr;

	KamataEngine::Vector3 targetPosition_;
	static inline const float kInterpolationRate = 0.08f;
};