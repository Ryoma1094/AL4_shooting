#include "CameraController.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

void CameraController::Initialize(KamataEngine::Camera* camera) {
	camera_ = camera;
	camera_->Initialize();
	// 斜め見下ろしのためのオフセット（上空15.0f、手前-15.0f）
	targetOffset_ = {0.0f, 15.0f, -15.0f};
}

Vector3 Lerp(const Vector3& start, const Vector3& end, float t) { return {std::lerp(start.x, end.x, t), std::lerp(start.y, end.y, t), std::lerp(start.z, end.z, t)}; }

void CameraController::Update() {
	if (!target_)
		return;
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform();

	targetPosition_.x = targetWorldTransform.translation_.x + targetOffset_.x;
	targetPosition_.y = targetWorldTransform.translation_.y + targetOffset_.y;
	targetPosition_.z = targetWorldTransform.translation_.z + targetOffset_.z;

	// 追従
	camera_->translation_ = Lerp(camera_->translation_, targetPosition_, kInterpolationRate);

	// 斜め見下ろす（約45度の角度。1.57f(pi/2)だと真下になるため調整）
	camera_->rotation_.x = 0.8f;

	camera_->UpdateMatrix();
}

void CameraController::Reset() {
	if (!target_)
		return;
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform();
	camera_->translation_.x = targetWorldTransform.translation_.x + targetOffset_.x;
	camera_->translation_.y = targetWorldTransform.translation_.y + targetOffset_.y;
	camera_->translation_.z = targetWorldTransform.translation_.z + targetOffset_.z;

	// リセット時も斜めの角度を適用する
	camera_->rotation_.x = 0.8f;

	camera_->UpdateMatrix();
}