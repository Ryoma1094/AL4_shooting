#include "BossEnemy.h"
#include "GameScene.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

void BossEnemy::Initialize(Model* model, Camera* camera, const Vector3& position) {
	assert(model);
	model_ = model;
	camera_ = camera;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};

	hp_ = kMaxHp;
	isDead_ = false;
	isCollisionDisabled_ = false;
	nearTimer_ = 0.0f;

	behavior_ = Behavior::kSpawn;
	behaviorRequest_ = Behavior::kUnknown;
	BehaviorSpawnInitialize();
}

void BossEnemy::Update(Player* player) {
	if (invincibleTimer_ > 0.0f) {
		invincibleTimer_ -= 1.0f / 60.0f;
	}

	if (player && behavior_ != Behavior::kBlowAway && behavior_ != Behavior::kDeath && behavior_ != Behavior::kDamaged) {
		Vector3 pPos = player->GetWorldPosition();
		Vector3 mPos = worldTransform_.translation_;
		float dist = std::sqrt(std::pow(pPos.x - mPos.x, 2.0f) + std::pow(pPos.z - mPos.z, 2.0f));

		if (dist <= kNearDistance) {
			nearTimer_ += 1.0f / 60.0f;
			if (nearTimer_ >= kBlowAwayTime) {
				behaviorRequest_ = Behavior::kBlowAway;
				nearTimer_ = 0.0f;
			}
		} else {
			nearTimer_ = 0.0f;
		}
	}

	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;

		switch (behavior_) {
		case Behavior::kWait:
			BehaviorWaitInitialize();
			break;
		case Behavior::kApproach:
			BehaviorApproachInitialize();
			break;
		case Behavior::kBlowAway:
			BehaviorBlowAwayInitialize();
			break;
		case Behavior::kCharge:
			BehaviorChargeInitialize(player);
			break;
		case Behavior::kDamaged:
			BehaviorDamagedInitialize();
			break;
		case Behavior::kDeath:
			BehaviorDeathInitialize();
			break;
		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
	}

	switch (behavior_) {
	case Behavior::kSpawn:
		BehaviorSpawnUpdate();
		break;
	case Behavior::kWait:
		BehaviorWaitUpdate(player);
		break;
	case Behavior::kApproach:
		BehaviorApproachUpdate(player);
		break;
	case Behavior::kBlowAway:
		BehaviorBlowAwayUpdate(player);
		break;
	case Behavior::kCharge:
		BehaviorChargeUpdate();
		break;
	case Behavior::kDamaged:
		BehaviorDamagedUpdate();
		break;
	case Behavior::kDeath:
		BehaviorDeathUpdate();
		break;
	default:
		break;
	}

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void BossEnemy::BehaviorSpawnInitialize() { stateTimer_ = 0.0f; }

void BossEnemy::BehaviorSpawnUpdate() {
	stateTimer_ += 1.0f / 60.0f;
	if (stateTimer_ >= 1.0f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::BehaviorWaitInitialize() { stateTimer_ = 0.0f; }

void BossEnemy::BehaviorWaitUpdate(Player* player) {
	stateTimer_ += 1.0f / 60.0f;

	if (!player)
		return;

	if (stateTimer_ >= 0.5f) {
		Vector3 pPos = player->GetWorldPosition();
		Vector3 mPos = worldTransform_.translation_;
		float dist = std::sqrt(std::pow(pPos.x - mPos.x, 2.0f) + std::pow(pPos.z - mPos.z, 2.0f));

		if (dist >= kFarDistance) {
			behaviorRequest_ = Behavior::kCharge;
		} else {
			behaviorRequest_ = Behavior::kApproach;
		}
	}
}

void BossEnemy::BehaviorApproachInitialize() { stateTimer_ = 0.0f; }

void BossEnemy::BehaviorApproachUpdate(Player* player) {
	stateTimer_ += 1.0f / 60.0f;

	if (player) {
		Vector3 pPos = player->GetWorldPosition();
		Vector3 mPos = worldTransform_.translation_;

		float diffX = pPos.x - mPos.x;
		float diffZ = pPos.z - mPos.z;
		float dist = std::sqrt(diffX * diffX + diffZ * diffZ);

		if (dist > 0.001f) {
			float dirX = diffX / dist;
			float dirZ = diffZ / dist;

			worldTransform_.translation_.x += dirX * kApproachSpeed;
			worldTransform_.translation_.z += dirZ * kApproachSpeed;
			worldTransform_.rotation_.y = std::atan2(dirX, dirZ);
		}
	}

	if (stateTimer_ >= 2.0f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::BehaviorBlowAwayInitialize() { stateTimer_ = 0.0f; }

void BossEnemy::BehaviorBlowAwayUpdate(Player* player) {
	stateTimer_ += 1.0f / 60.0f;

	if (stateTimer_ < 0.4f) {
		worldTransform_.rotation_.y += 0.3f;
	} else if (stateTimer_ >= 0.4f && stateTimer_ < 0.5f) {
		if (player) {
			Vector3 pPos = player->GetWorldPosition();
			Vector3 mPos = worldTransform_.translation_;
			float dist = std::sqrt(std::pow(pPos.x - mPos.x, 2.0f) + std::pow(pPos.z - mPos.z, 2.0f));
			if (dist <= kNearDistance) {
				// 吹き飛ばし処理を後でプレイヤー側に追加する
				player->RequestKnockback();
			}
		}
	} else if (stateTimer_ >= 1.0f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::BehaviorChargeInitialize(Player* player) {
	stateTimer_ = 0.0f;
	if (player) {
		Vector3 pPos = player->GetWorldPosition();
		Vector3 mPos = worldTransform_.translation_;

		chargeTargetX_ = pPos.x;
		chargeTargetZ_ = pPos.z;

		float diffX = pPos.x - mPos.x;
		float diffZ = pPos.z - mPos.z;
		float dist = std::sqrt(diffX * diffX + diffZ * diffZ);

		if (dist > 0.001f) {
			chargeDir_.x = diffX / dist;
			chargeDir_.z = diffZ / dist;
			worldTransform_.rotation_.y = std::atan2(chargeDir_.x, chargeDir_.z);
		}
	}
}

void BossEnemy::BehaviorChargeUpdate() {
	worldTransform_.translation_.x += chargeDir_.x * kChargeSpeed;
	worldTransform_.translation_.z += chargeDir_.z * kChargeSpeed;

	stateTimer_ += 1.0f / 60.0f;

	float diffX = chargeTargetX_ - worldTransform_.translation_.x;
	//float diffZ = chargeTargetZ_ - worldTransform_.translation_.z;

	// ターゲット座標を通り過ぎたかの簡易判定
	if ((chargeDir_.x > 0 && diffX < 0) || (chargeDir_.x < 0 && diffX > 0) || stateTimer_ >= 2.0f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::BehaviorDamagedInitialize() {
	stateTimer_ = 0.0f;
	invincibleTimer_ = kInvincibleDuration;
}

void BossEnemy::BehaviorDamagedUpdate() {
	stateTimer_ += 1.0f / 60.0f;
	if (stateTimer_ >= 0.3f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::BehaviorDeathInitialize() {
	stateTimer_ = 0.0f;
	isCollisionDisabled_ = true;
}

void BossEnemy::BehaviorDeathUpdate() {
	stateTimer_ += 1.0f / 60.0f;
	worldTransform_.rotation_.y += 0.4f;

	if (stateTimer_ >= 2.0f) {
		isDead_ = true;
	}
}

void BossEnemy::OnCollision(Player* player) {
	if (player->IsAttack() && invincibleTimer_ <= 0.0f) {
		hp_--;

		Vector3 effectPos = GetWorldPosition();
		if (gameScene_) {
			gameScene_->CreateHitEffect(effectPos);
		}

		if (hp_ <= 0) {
			behaviorRequest_ = Behavior::kDeath;
		} else {
			behaviorRequest_ = Behavior::kDamaged;
		}
	}
}

void BossEnemy::Draw() {
	if (isDead_)
		return;
	Model::PreDraw();
	model_->Draw(worldTransform_, *camera_);
	Model::PostDraw();
}

Vector3 BossEnemy::GetWorldPosition() { return {worldTransform_.matWorld_.m[3][0], worldTransform_.matWorld_.m[3][1], worldTransform_.matWorld_.m[3][2]}; }

BossEnemy::AABB BossEnemy::GetAABB() {
	BossEnemy::AABB aabb;
	Vector3 center = GetWorldPosition();
	aabb.min = {center.x - kWidth / 2.0f, center.y - kHeight / 2.0f, center.z - kWidth / 2.0f};
	aabb.max = {center.x + kWidth / 2.0f, center.y + kHeight / 2.0f, center.z + kWidth / 2.0f};
	return aabb;
}