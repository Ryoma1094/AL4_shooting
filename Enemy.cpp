#include "Enemy.h"
#include "GameScene.h"
#include "KamataEngine.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include "SoundManager.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

namespace {

// 種類ごとの基本ステータス
struct Stats {
	int hp;            // HP
	float speed;       // 歩く速さ(1フレーム)
	float scale;       // 大きさの倍率
	int contactDamage; // 接触ダメージ
};

Stats GetStats(Enemy::Type type) {
	switch (type) {
	case Enemy::Type::kMini:
		return {1, 0.115f, 0.6f, 1};
	case Enemy::Type::kTank:
		return {12, 0.045f, 1.3f, 2};
	case Enemy::Type::kRusher:
		return {4, 0.07f, 1.0f, 1};
	case Enemy::Type::kNormal:
	default:
		return {3, 0.08f, 1.0f, 1};
	}
}

} // namespace

void Enemy::Initialize(Model* model, Camera* camera, const Vector3& position, Type type, float hpScale, float speedScale) {
	assert(model);

	model_ = model;
	camera_ = camera;

	// 種類とウェーブの強化倍率からステータスを決める
	const Stats stats = GetStats(type);
	type_ = type;
	scale_ = stats.scale;
	speedScale_ = speedScale;
	speed_ = stats.speed * speedScale;
	contactDamage_ = stats.contactDamage;
	hp_ = (std::max)(1, static_cast<int>(std::lround(static_cast<float>(stats.hp) * hpScale)));

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {scale_, scale_, scale_};

	walkTimer_ = 0.0f;
	deathTimer_ = 0.0f;

	rushState_ = RushState::kChase;
	rushTimer_ = 0.0f;
	rushDirX_ = 0.0f;
	rushDirZ_ = 1.0f;

	isDead_ = false;
	isCollisionDisabled_ = false;
	killed_ = false;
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

// プレイヤーへの方向(X・Z平面の単位ベクトル)
bool Enemy::GetDirectionToPlayer(Player* player, float& dirX, float& dirZ) {
	if (!player) {
		return false;
	}

	Vector3 playerPos = player->GetWorldPosition();

	float diffX = playerPos.x - worldTransform_.translation_.x;
	float diffZ = playerPos.z - worldTransform_.translation_.z;

	// X・Z平面上の距離
	float distance = std::sqrt(diffX * diffX + diffZ * diffZ);

	// プレイヤーと重なっているときは方向が決まらない
	if (distance <= 0.001f) {
		return false;
	}

	// 方向ベクトルを正規化して、斜めでも速度が一定になるようにする
	dirX = diffX / distance;
	dirZ = diffZ / distance;
	return true;
}

// プレイヤーに向かって歩く
void Enemy::ChaseMove(Player* player, float speed) {
	float directionX = 0.0f;
	float directionZ = 0.0f;
	if (GetDirectionToPlayer(player, directionX, directionZ)) {
		worldTransform_.translation_.x += directionX * speed;
		worldTransform_.translation_.z += directionZ * speed;

		// モデルの正面を移動方向へ向ける
		worldTransform_.rotation_.y = std::atan2(directionX, directionZ);
	}
}

// いちごオレ: 追いかける → 震える(予告) → 突進 を繰り返す
void Enemy::UpdateRush(Player* player) {
	rushTimer_ += 1.0f / 60.0f;

	switch (rushState_) {
	case RushState::kChase:
		ChaseMove(player, speed_);
		if (rushTimer_ >= kRushChaseTime) {
			rushState_ = RushState::kWindup;
			rushTimer_ = 0.0f;
			SoundManager::GetInstance()->PlaySE(SoundManager::SE::kRush);
		}
		break;

	case RushState::kWindup: {
		// その場で震えながらプレイヤーの方を向き、突進する方向を決める
		float directionX = 0.0f;
		float directionZ = 0.0f;
		if (GetDirectionToPlayer(player, directionX, directionZ)) {
			rushDirX_ = directionX;
			rushDirZ_ = directionZ;
			worldTransform_.rotation_.y = std::atan2(directionX, directionZ);
		}

		float wobble = 1.0f + std::sin(rushTimer_ * 40.0f) * 0.12f;
		worldTransform_.scale_ = {scale_ * wobble, scale_ * (2.0f - wobble), scale_ * wobble};

		if (rushTimer_ >= kRushWindupTime) {
			worldTransform_.scale_ = {scale_, scale_, scale_};
			rushState_ = RushState::kDash;
			rushTimer_ = 0.0f;
		}
		break;
	}

	case RushState::kDash:
		// 決めた方向へまっすぐ進む
		worldTransform_.translation_.x += rushDirX_ * kRushSpeed * speedScale_;
		worldTransform_.translation_.z += rushDirZ_ * kRushSpeed * speedScale_;

		if (rushTimer_ >= kRushDashTime) {
			rushState_ = RushState::kChase;
			rushTimer_ = 0.0f;
		}
		break;
	}
}

void Enemy::BehaviorWalkUpdate(Player* player) {
	if (type_ == Type::kRusher) {
		UpdateRush(player);
	} else {
		ChaseMove(player, speed_);
	}

	// 歩行アニメーション
	walkTimer_ += 1.0f / 60.0f;
	float param = std::sin(2.0f * std::numbers::pi_v<float> * walkTimer_ / kWalkMotionTime);
	float degree = kWalkMotionAngleStart + (kWalkMotionAngleEnd - kWalkMotionAngleStart) * (param + 1.0f) / 2.0f;
	worldTransform_.rotation_.x = degree * (std::numbers::pi_v<float> / 180.0f);

	// 突進中は前のめりにする
	if (type_ == Type::kRusher && rushState_ == RushState::kDash) {
		worldTransform_.rotation_.x = 0.35f;
	}

	// ワールド行列を更新
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void Enemy::BehaviorDeathInitialize() {
	deathTimer_ = 0.0f;
	isCollisionDisabled_ = true;
	// 震えている途中で倒されても、元の大きさに戻す
	worldTransform_.scale_ = {scale_, scale_, scale_};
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

void Enemy::TakeDamage(int damage) {
	if (!CanBeHit()) {
		return;
	}

	hp_ -= damage;
	if (hp_ <= 0) {
		behaviorRequest_ = Behavior::kDeath;
		killed_ = true;
	}
}

// 種類ごとの基本スコア
int Enemy::GetScoreValue() const {
	switch (type_) {
	case Type::kMini:
		return 5;
	case Type::kTank:
		return 50;
	case Type::kRusher:
		return 30;
	case Type::kNormal:
	default:
		return 10;
	}
}

// プレイヤーに接触したらダメージを与える(無敵時間はPlayer側で管理)
void Enemy::OnCollision(Player* player) {
	if (player) {
		player->TakeDamage(contactDamage_);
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

	// 種類ごとの大きさに合わせる
	const float halfWidth = kWidth * scale_ / 2.0f;
	const float halfHeight = kHeight * scale_ / 2.0f;
	const float halfDepth = kDepth * scale_ / 2.0f;

	aabb.min = {center.x - halfWidth, center.y - halfHeight, center.z - halfDepth};
	aabb.max = {center.x + halfWidth, center.y + halfHeight, center.z + halfDepth};

	return aabb;
}
