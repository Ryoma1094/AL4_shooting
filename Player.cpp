#define NOMINMAX
#include "Player.h"
#include "MyMatrix4x4.h"

#include <Windows.h>
#include <Xinput.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

#pragma comment(lib, "Xinput.lib")

using namespace KamataEngine;

// =========================================================
// イージング関数
// =========================================================

float EaseInOut(float x) { return x * x * (3.0f - 2.0f * x); }

float EaseIn(float start, float end, float t) {
	t = std::clamp(t, 0.0f, 1.0f);
	float easeT = t * t;
	return std::lerp(start, end, easeT);
}

float EaseOut(float start, float end, float t) {
	t = std::clamp(t, 0.0f, 1.0f);
	float easeT = 1.0f - (1.0f - t) * (1.0f - t);
	return std::lerp(start, end, easeT);
}

// =========================================================
// 初期化
// =========================================================

void Player::Initialize(Model* model, Model* modelAttack, Camera* camera, const Vector3& position) {
	assert(model);
	assert(modelAttack);

	model_ = model;
	modelAttack_ = modelAttack;
	camera_ = camera;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};

	worldTransformAttack_.Initialize();

	// 最初はX軸のプラス方向を向く
	facingDirection_ = {1.0f, 0.0f, 0.0f};
	lrDirection_ = LRDirection::kRight;
	turnFirstRotationY_ = worldTransform_.rotation_.y;
	targetRotationY_ = worldTransform_.rotation_.y;
	turnTimer_ = 0.0f;

	velocity_ = {};
	behavior_ = Behavior::kRoot;
	behaviorRequest_ = Behavior::kUnknown;
	isKnockbackRequested_ = false;
	useKnockbackDirection_ = false;
	isDead_ = false;

	hp_ = kMaxHP;
	invincibleTimer_ = 0.0f;

	UpdateMatrix();
}

// =========================================================
// 各ビヘイビアの初期化
// =========================================================

void Player::BehaviorRootInitialize() {
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};
	velocity_ = {};
}

void Player::BehaviorAttackInitialize() {
	attackParameter_ = 0;
	attackPhase_ = AttackPhase::kCharge;
	velocity_ = {};
}

void Player::BehaviorKnockbackInitialize() {
	knockbackParameter_ = 0;
	knockbackPhase_ = KnockbackPhase::kBlow;
	velocity_ = {};
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};
}

// =========================================================
// 更新処理
// =========================================================

void Player::Update() {
	// 無敵時間を進める
	invincibleTimer_ = std::max(invincibleTimer_ - 1.0f / 60.0f, 0.0f);

	// 外部から受け取ったノックバック要求を処理
	if (isKnockbackRequested_) {
		behaviorRequest_ = Behavior::kKnockback;
		isKnockbackRequested_ = false;
		useKnockbackDirection_ = false;
	}

	// ビヘイビアの切り替え
	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;

		switch (behavior_) {
		case Behavior::kRoot:
		default:
			BehaviorRootInitialize();
			break;
		case Behavior::kAttack:
			BehaviorAttackInitialize();
			break;
		case Behavior::kKnockback:
			BehaviorKnockbackInitialize();
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
	}

	// 現在のビヘイビアを実行
	switch (behavior_) {
	case Behavior::kRoot:
	default:
		BehaviorRootUpdate();
		break;
	case Behavior::kAttack:
		BehaviorAttackUpdate();
		break;
	case Behavior::kKnockback:
		BehaviorKnockbackUpdate();
		break;
	}
}

// =========================================================
// 武器
// =========================================================

void Player::UpdateWeapons(std::list<Enemy*>& enemies, BossEnemy* boss, GameScene* scene) {
	WeaponContext ctx;
	ctx.playerPos = GetWorldPosition();
	ctx.facing = facingDirection_;
	ctx.enemies = &enemies;
	ctx.boss = boss;
	ctx.scene = scene;

	for (auto& weapon : weapons_) {
		weapon->Update(ctx);
	}
}

void Player::DrawWeapons() {
	for (auto& weapon : weapons_) {
		weapon->Draw();
	}
}

// =========================================================
// ダメージ
// =========================================================

bool Player::TakeDamage(int damage) {
	if (invincibleTimer_ > 0.0f || isDead_) {
		return false;
	}

	hp_ -= damage;
	invincibleTimer_ = kInvincibleTime;

	if (hp_ <= 0) {
		hp_ = 0;
		isDead_ = true;
	}
	return true;
}

void Player::RequestKnockbackFrom(const Vector3& sourcePosition) {
	if (isDead_) {
		return;
	}
	const Vector3 pos = GetWorldPosition();
	float dx = pos.x - sourcePosition.x;
	float dz = pos.z - sourcePosition.z;
	const float len = std::sqrt(dx * dx + dz * dz);
	if (len > 0.001f) {
		dx /= len;
		dz /= len;
	} else {
		dx = -facingDirection_.x;
		dz = -facingDirection_.z;
	}
	knockbackDirection_ = {dx, 0.0f, dz};
	useKnockbackDirection_ = true;
	isKnockbackRequested_ = true;
}

// =========================================================
// 通常行動
// =========================================================

void Player::BehaviorRootUpdate() {
	// 攻撃は武器が自動で行うため、ここでは入力による攻撃開始はしない
	Move();

	// マップチップ判定や重力は使わず、X・Z平面を自由に移動する
	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.z += velocity_.z;

	UpdateRotation();
	UpdateMatrix();
}

// =========================================================
// 攻撃行動(旧・突進攻撃。現在は開始されないが残してある)
// =========================================================

void Player::BehaviorAttackUpdate() {
	attackParameter_++;
	velocity_ = {};

	switch (attackPhase_) {
	case AttackPhase::kCharge:
	default: {
		float t = static_cast<float>(attackParameter_) / static_cast<float>(kChargeTime);
		worldTransform_.scale_.z = EaseOut(2.0f, 0.6f, t);
		worldTransform_.scale_.y = EaseOut(2.0f, 3.2f, t);

		if (attackParameter_ >= kChargeTime) {
			attackPhase_ = AttackPhase::kDash;
			attackParameter_ = 0;
		}
		break;
	}

	case AttackPhase::kDash: {
		float t = static_cast<float>(attackParameter_) / static_cast<float>(kDashTime);
		worldTransform_.scale_.z = EaseOut(0.6f, 2.6f, t);
		worldTransform_.scale_.y = EaseIn(3.2f, 1.4f, t);

		// 最後に向いていた方向へX・Z平面上を突進
		velocity_.x = facingDirection_.x * kAttackVelocity;
		velocity_.z = facingDirection_.z * kAttackVelocity;

		if (attackParameter_ >= kDashTime) {
			attackPhase_ = AttackPhase::kRecoil;
			attackParameter_ = 0;
		}
		break;
	}

	case AttackPhase::kRecoil: {
		float t = static_cast<float>(attackParameter_) / static_cast<float>(kRecoilTime);
		worldTransform_.scale_.z = EaseOut(2.6f, 2.0f, t);
		worldTransform_.scale_.y = EaseOut(1.4f, 2.0f, t);

		if (attackParameter_ >= kRecoilTime) {
			behaviorRequest_ = Behavior::kRoot;
		}
		break;
	}
	}

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.z += velocity_.z;

	worldTransformAttack_.translation_ = worldTransform_.translation_;
	worldTransformAttack_.rotation_ = worldTransform_.rotation_;

	UpdateMatrix();

	worldTransformAttack_.matWorld_ = MakeAffineMatrix(worldTransformAttack_.scale_, worldTransformAttack_.rotation_, worldTransformAttack_.translation_);
	worldTransformAttack_.TransferMatrix();
}

// =========================================================
// ノックバック行動
// =========================================================

void Player::BehaviorKnockbackUpdate() {
	knockbackParameter_++;
	velocity_ = {};

	switch (knockbackPhase_) {
	case KnockbackPhase::kBlow:
	default: {
		// 外から向きを指定されていれば、その向きへ。なければ向いている方向と反対へ弾き飛ばす
		if (useKnockbackDirection_) {
			velocity_.x = knockbackDirection_.x * kKnockbackVelocity;
			velocity_.z = knockbackDirection_.z * kKnockbackVelocity;
		} else {
			velocity_.x = -facingDirection_.x * kKnockbackVelocity;
			velocity_.z = -facingDirection_.z * kKnockbackVelocity;
		}

		if (knockbackParameter_ >= kBlowTime) {
			knockbackPhase_ = KnockbackPhase::kStance;
			knockbackParameter_ = 0;
		}
		break;
	}

	case KnockbackPhase::kStance: {
		// その場で体勢を立て直す
		if (knockbackParameter_ >= kStanceTime) {
			behaviorRequest_ = Behavior::kRoot;
			useKnockbackDirection_ = false;
		}
		break;
	}
	}

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.z += velocity_.z;
	UpdateMatrix();
}

// =========================================================
// X・Z平面の移動
// =========================================================

void Player::Move() {
	Vector3 inputDirection{};
	Input* input = Input::GetInstance();

	// キーボード入力（WASD）
	if (input->PushKey(DIK_A)) {
		inputDirection.x -= 1.0f;
	}
	if (input->PushKey(DIK_D)) {
		inputDirection.x += 1.0f;
	}
	if (input->PushKey(DIK_W)) {
		inputDirection.z += 1.0f;
	}
	if (input->PushKey(DIK_S)) {
		inputDirection.z -= 1.0f;
	}

	// XInput対応コントローラーの左スティック入力
	XINPUT_STATE controllerState{};
	if (XInputGetState(0, &controllerState) == ERROR_SUCCESS) {
		float stickX = static_cast<float>(controllerState.Gamepad.sThumbLX) / 32767.0f;
		float stickY = static_cast<float>(controllerState.Gamepad.sThumbLY) / 32767.0f;

		// スティックの傾きが小さいときは入力を無視する（デッドゾーン）
		float stickLength = std::sqrt(stickX * stickX + stickY * stickY);
		if (stickLength > kStickDeadZone) {
			float inputStrength = std::min(stickLength, 1.0f);
			inputDirection.x += (stickX / stickLength) * inputStrength;
			inputDirection.z += (stickY / stickLength) * inputStrength;
		}
	}

	// 斜め移動やキーボードとスティックの同時入力で速くなりすぎないようにする
	float inputLength = std::sqrt(inputDirection.x * inputDirection.x + inputDirection.z * inputDirection.z);
	if (inputLength > 1.0f) {
		inputDirection.x /= inputLength;
		inputDirection.z /= inputLength;
		inputLength = 1.0f;
	}

	// 入力方向を移動量へ変換。Y方向は常に0
	velocity_.x = inputDirection.x * kMoveSpeed;
	velocity_.y = 0.0f;
	velocity_.z = inputDirection.z * kMoveSpeed;

	// 入力がある場合は、その方向をプレイヤーの向きとして記録
	if (inputLength > 0.001f) {
		facingDirection_.x = inputDirection.x / inputLength;
		facingDirection_.y = 0.0f;
		facingDirection_.z = inputDirection.z / inputLength;

		if (std::abs(facingDirection_.x) > 0.001f) {
			lrDirection_ = facingDirection_.x >= 0.0f ? LRDirection::kRight : LRDirection::kLeft;
		}

		float desiredRotationY = std::atan2(facingDirection_.x, facingDirection_.z);
		float rotationDifference = std::remainder(desiredRotationY - worldTransform_.rotation_.y, 2.0f * std::numbers::pi_v<float>);

		// 向きが変わったら目標角度を更新する。
		// 回転中はタイマーをリセットせず、アナログ入力にも追従させる。
		if (std::abs(rotationDifference) > 0.02f) {
			targetRotationY_ = desiredRotationY;
			if (turnTimer_ <= 0.0f) {
				turnFirstRotationY_ = worldTransform_.rotation_.y;
				turnTimer_ = kTimeTurn;
			}
		}
	}
}

// =========================================================
// 回転・行列更新
// =========================================================

void Player::UpdateRotation() {
	if (turnTimer_ <= 0.0f) {
		return;
	}

	turnTimer_ -= 1.0f / 60.0f;
	turnTimer_ = std::max(turnTimer_, 0.0f);

	float t = 1.0f - turnTimer_ / kTimeTurn;
	t = EaseInOut(t);

	float rotationDifference = std::remainder(targetRotationY_ - turnFirstRotationY_, 2.0f * std::numbers::pi_v<float>);
	worldTransform_.rotation_.y = turnFirstRotationY_ + rotationDifference * t;
}

void Player::UpdateMatrix() {
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

// =========================================================
// 座標・当たり判定用情報
// =========================================================

Vector3 Player::GetWorldPosition() {
	Vector3 worldPos{};
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];
	return worldPos;
}

Player::AABB Player::GetAABB() {
	AABB aabb{};
	Vector3 center = GetWorldPosition();

	aabb.min.x = center.x - kWidth / 2.0f;
	aabb.min.y = center.y - kHeight / 2.0f;
	aabb.min.z = center.z - kDepth / 2.0f;

	aabb.max.x = center.x + kWidth / 2.0f;
	aabb.max.y = center.y + kHeight / 2.0f;
	aabb.max.z = center.z + kDepth / 2.0f;

	return aabb;
}

// =========================================================
// 描画
// =========================================================

void Player::Draw() {
	Model::PreDraw();

	// ダメージを受けたあとの無敵時間中は、点滅して「いま攻撃を受けた」とわかるようにする
	// (死亡後は点滅させない)
	const bool blinkHidden = !isDead_ && invincibleTimer_ > 0.0f && (static_cast<int>(invincibleTimer_ * 60.0f) / 3) % 2 == 0;
	if (!blinkHidden) {
		model_->Draw(worldTransform_, *camera_);
	}

	if (behavior_ == Behavior::kAttack) {
		modelAttack_->Draw(worldTransformAttack_, *camera_);
	}

	Model::PostDraw();
}

// =========================================================
// 敵との衝突(ダメージ処理は Enemy::OnCollision 側で行う)
// =========================================================

void Player::OnCollision(const Enemy* enemy) { (void)enemy; }
