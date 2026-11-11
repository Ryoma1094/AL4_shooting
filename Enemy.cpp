#include "Enemy.h"
#include "GameScene.h"
#include "KamataEngine.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

void Enemy::Initialize(Model* model, Camera* camera, const Vector3& position) {
	assert(model);

	model_ = model;
	camera_ = camera;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};

	walkTimer_ = 0.0f;
	deathTimer_ = 0.0f;

	isDead_ = false;
	isCollisionDisabled_ = false;
	behavior_ = Behavior::kWalk;
	behaviorRequest_ = Behavior::kUnknown;

	// 初期状態のワールド行列を作成
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void Enemy::Update(Player* player) {
	// 行動状態の切り替え
	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;

		switch (behavior_) {
		case Behavior::kWalk:
			BehaviorWalkInitialize();
			break;
		case Behavior::kDeath:
			BehaviorDeathInitialize();
			break;
		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
	}

	// 現在の行動を更新
	switch (behavior_) {
	case Behavior::kWalk:
		BehaviorWalkUpdate(player);
		break;
	case Behavior::kDeath:
		BehaviorDeathUpdate();
		break;
	default:
		break;
	}
}

void Enemy::BehaviorWalkInitialize() {}

void Enemy::BehaviorWalkUpdate(Player* player) {
	// プレイヤーのX・Z座標へ向かう方向を計算
	if (player) {
		Vector3 playerPos = player->GetWorldPosition();

		float diffX = playerPos.x - worldTransform_.translation_.x;
		float diffZ = playerPos.z - worldTransform_.translation_.z;

		// X・Z平面上の距離
		float distance = std::sqrt(diffX * diffX + diffZ * diffZ);

		// プレイヤーと重なっていない場合だけ移動する
		if (distance > 0.001f) {
			// 方向ベクトルを正規化して、斜めでも速度が一定になるようにする
			float directionX = diffX / distance;
			float directionZ = diffZ / distance;

			worldTransform_.translation_.x += directionX * kWalkSpeed;
			worldTransform_.translation_.z += directionZ * kWalkSpeed;

			// モデルの正面を移動方向へ向ける
			worldTransform_.rotation_.y = std::atan2(directionX, directionZ);
		}
	}

	// 歩行アニメーション
	walkTimer_ += 1.0f / 60.0f;
	float param = std::sin(2.0f * std::numbers::pi_v<float> * walkTimer_ / kWalkMotionTime);
	float degree = kWalkMotionAngleStart + (kWalkMotionAngleEnd - kWalkMotionAngleStart) * (param + 1.0f) / 2.0f;
	worldTransform_.rotation_.x = degree * (std::numbers::pi_v<float> / 180.0f);

	// ワールド行列を更新
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void Enemy::BehaviorDeathInitialize() {
	deathTimer_ = 0.0f;
	isCollisionDisabled_ = true;
}

void Enemy::BehaviorDeathUpdate() {
	deathTimer_ += 1.0f / 60.0f;
	float t = std::clamp(deathTimer_ / kDeathDuration, 0.0f, 1.0f);

	worldTransform_.rotation_.y += 0.4f;
	worldTransform_.rotation_.x = std::lerp(0.0f, std::numbers::pi_v<float>, t);

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();

	if (deathTimer_ >= kDeathDuration) {
		isDead_ = true;
	}
}

void Enemy::OnCollision(Player* player) {
	if (player && player->IsAttack()) {
		behaviorRequest_ = Behavior::kDeath;

		Vector3 enemyPos = GetWorldPosition();
		Vector3 playerPos = player->GetWorldPosition();

		Vector3 effectPos = {(enemyPos.x + playerPos.x) / 2.0f, (enemyPos.y + playerPos.y) / 2.0f, (enemyPos.z + playerPos.z) / 2.0f};

		if (gameScene_) {
			gameScene_->CreateHitEffect(effectPos);
		}
	}
}

void Enemy::Draw() {
	if (isDead_) {
		return;
	}

	Model::PreDraw();
	model_->Draw(worldTransform_, *camera_);
	Model::PostDraw();
}

Vector3 Enemy::GetWorldPosition() { return {worldTransform_.matWorld_.m[3][0], worldTransform_.matWorld_.m[3][1], worldTransform_.matWorld_.m[3][2]}; }

Enemy::AABB Enemy::GetAABB() {
	Enemy::AABB aabb;
	Vector3 center = GetWorldPosition();

	aabb.min = {center.x - kWidth / 2.0f, center.y - kHeight / 2.0f, center.z - 1.5f};
	aabb.max = {center.x + kWidth / 2.0f, center.y + kHeight / 2.0f, center.z + 1.5f};

	return aabb;
}