#include "BossEnemy.h"
#include "FieldGround.h"
#include "GameScene.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include "SoundManager.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <random>
#include <utility>

using namespace KamataEngine;

namespace {
constexpr float kDt = 1.0f / 60.0f;
const float kPi = std::numbers::pi_v<float>;
} // namespace

void BossEnemy::Initialize(Model* model, Camera* camera, const Vector3& position, int maxHp) {
	assert(model);
	model_ = model;
	camera_ = camera;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};

	maxHp_ = (std::max)(1, maxHp);
	hp_ = maxHp_;
	invincibleTimer_ = 0.0f;
	enraged_ = false;
	isDead_ = false;
	isCollisionDisabled_ = false;
	lastAttack_ = Behavior::kUnknown;
	shockTimer_ = 0.0f;
	bullets_.clear();

	for (TelegraphSlot& slot : telegraphs_) {
		slot.worldTransform.Initialize();
		slot.color.Initialize();
		slot.active = false;
	}

	behavior_ = Behavior::kSpawn;
	behaviorRequest_ = Behavior::kUnknown;
	stateTimer_ = 0.0f;
}

void BossEnemy::SetEffectModels(Model* bullet, Model* telegraphCircle, Model* telegraphLine) {
	modelBullet_ = bullet;
	modelCircle_ = telegraphCircle;
	modelLine_ = telegraphLine;
}

// =========================================================
// 更新
// =========================================================
void BossEnemy::Update(Player* player) {
	if (invincibleTimer_ > 0.0f) {
		invincibleTimer_ -= kDt;
	}

	// 予告は毎フレーム、必要なものだけ立て直す
	for (TelegraphSlot& slot : telegraphs_) {
		slot.active = false;
	}

	// 行動の切り替え
	if (behaviorRequest_ != Behavior::kUnknown) {
		const Behavior next = behaviorRequest_;
		behaviorRequest_ = Behavior::kUnknown;
		ChangeBehavior(next, player);
	}

	switch (behavior_) {
	case Behavior::kSpawn:
		UpdateSpawn();
		break;
	case Behavior::kWait:
		UpdateWait(player);
		break;
	case Behavior::kApproach:
		UpdateApproach(player);
		break;
	case Behavior::kSpin:
		UpdateSpin(player);
		break;
	case Behavior::kCharge:
		UpdateCharge(player);
		break;
	case Behavior::kSlam:
		UpdateSlam(player);
		break;
	case Behavior::kShoot:
		UpdateShoot(player);
		break;
	case Behavior::kRecover:
		UpdateRecover();
		break;
	case Behavior::kDeath:
		UpdateDeath();
		break;
	default:
		break;
	}

	UpdateBullets(player);

	// 叩きつけの衝撃波(赤い輪が広がって消える)
	if (shockTimer_ > 0.0f) {
		shockTimer_ -= kDt;
		const float t = 1.0f - (std::max)(shockTimer_, 0.0f) / kShockTime;
		SetTelegraphCircle(2, shockCenter_, kSlamRadius * (0.3f + 0.7f * t), 0.7f * (1.0f - t));
	}

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void BossEnemy::ChangeBehavior(Behavior next, Player* player) {
	behavior_ = next;
	stateTimer_ = 0.0f;
	actionDone_ = false;
	volleyCount_ = 0;
	ResetPose();

	switch (next) {
	case Behavior::kSlam:
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kWarn);
		// 叩きつける場所は、予告が出た瞬間のプレイヤーの位置(そのあと動けば避けられる)
		startPos_ = worldTransform_.translation_;
		if (player) {
			targetPos_ = player->GetWorldPosition();
		} else {
			targetPos_ = startPos_;
		}
		targetPos_.y = 0.0f;
		FaceTo(targetPos_);
		break;
	case Behavior::kCharge:
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossCharge);
		if (player) {
			FaceTo(player->GetWorldPosition());
		}
		chargeDir_ = {std::sin(worldTransform_.rotation_.y), 0.0f, std::cos(worldTransform_.rotation_.y)};
		break;
	case Behavior::kShoot:
	case Behavior::kSpin:
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kWarn);
		if (player && next == Behavior::kShoot) {
			FaceTo(player->GetWorldPosition());
		}
		break;
	case Behavior::kDeath:
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossDie);
		isCollisionDisabled_ = true;
		bullets_.clear();
		shockTimer_ = 0.0f;
		break;
	default:
		break;
	}

	if (next == Behavior::kSlam || next == Behavior::kCharge || next == Behavior::kShoot || next == Behavior::kSpin) {
		lastAttack_ = next;
	}
}

void BossEnemy::ResetPose() {
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};
	worldTransform_.translation_.y = 0.0f;
	worldTransform_.rotation_.x = 0.0f;
	worldTransform_.rotation_.z = 0.0f;
}

void BossEnemy::FaceTo(const Vector3& target) {
	const float dx = target.x - worldTransform_.translation_.x;
	const float dz = target.z - worldTransform_.translation_.z;
	if (std::abs(dx) > 0.001f || std::abs(dz) > 0.001f) {
		worldTransform_.rotation_.y = std::atan2(dx, dz);
	}
}

float BossEnemy::DistanceTo(const Vector3& target) const {
	const float dx = target.x - worldTransform_.translation_.x;
	const float dz = target.z - worldTransform_.translation_.z;
	return std::sqrt(dx * dx + dz * dz);
}

// =========================================================
// 次の行動を決める(距離に合わせて、使う攻撃を変える)
// =========================================================
void BossEnemy::ChooseNextAction(Player* player) {
	if (!player) {
		behaviorRequest_ = Behavior::kApproach;
		return;
	}

	static std::mt19937 rng{std::random_device{}()};
	const float dist = DistanceTo(player->GetWorldPosition());

	std::vector<std::pair<Behavior, int>> candidates;
	if (dist <= kNearDistance) {
		candidates = {
		    {Behavior::kSpin,  5},
            {Behavior::kSlam,  3},
            {Behavior::kShoot, 1}
        };
	} else if (dist <= 13.0f) {
		candidates = {
		    {Behavior::kShoot,    3},
            {Behavior::kSlam,     3},
            {Behavior::kCharge,   3},
            {Behavior::kApproach, 1}
        };
	} else {
		candidates = {
		    {Behavior::kCharge,   4},
            {Behavior::kShoot,    3},
            {Behavior::kSlam,     2},
            {Behavior::kApproach, 1}
        };
	}

	// 同じ攻撃が続かないようにする(候補が1つだけなら仕方ない)
	if (candidates.size() > 1) {
		candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&](const std::pair<Behavior, int>& c) { return c.first == lastAttack_; }), candidates.end());
	}

	int total = 0;
	for (const auto& c : candidates) {
		total += c.second;
	}
	std::uniform_int_distribution<int> dice(0, total - 1);
	int pick = dice(rng);
	for (const auto& c : candidates) {
		if (pick < c.second) {
			behaviorRequest_ = c.first;
			return;
		}
		pick -= c.second;
	}
	behaviorRequest_ = Behavior::kApproach;
}

// =========================================================
// 各行動
// =========================================================
void BossEnemy::UpdateSpawn() {
	stateTimer_ += kDt;
	// 地面から大きくなりながら現れる
	const float t = std::clamp(stateTimer_ / 1.0f, 0.0f, 1.0f);
	const float s = 2.0f * t;
	worldTransform_.scale_ = {s, s, s};
	if (stateTimer_ >= 1.0f) {
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::UpdateWait(Player* player) {
	stateTimer_ += kDt;
	if (player) {
		FaceTo(player->GetWorldPosition());
	}
	if (stateTimer_ >= (enraged_ ? kWaitTime * 0.6f : kWaitTime)) {
		ChooseNextAction(player);
	}
}

void BossEnemy::UpdateApproach(Player* player) {
	stateTimer_ += kDt;

	if (player) {
		const Vector3 pPos = player->GetWorldPosition();
		const Vector3 mPos = worldTransform_.translation_;
		const float diffX = pPos.x - mPos.x;
		const float diffZ = pPos.z - mPos.z;
		const float dist = std::sqrt(diffX * diffX + diffZ * diffZ);

		if (dist > 0.001f) {
			const float speed = enraged_ ? kApproachSpeed * 1.4f : kApproachSpeed;
			worldTransform_.translation_.x += diffX / dist * speed;
			worldTransform_.translation_.z += diffZ / dist * speed;
			worldTransform_.rotation_.y = std::atan2(diffX, diffZ);
		}
		// 歩くたびに体が上下に弾む
		worldTransform_.translation_.y = std::abs(std::sin(stateTimer_ * 10.0f)) * 0.3f;

		if (dist <= kNearDistance * 0.8f) {
			behaviorRequest_ = Behavior::kWait;
			return;
		}
	}

	if (stateTimer_ >= kApproachTime) {
		behaviorRequest_ = Behavior::kWait;
	}
}

// ---- 回転攻撃(近距離) ----
void BossEnemy::UpdateSpin(Player* player) {
	stateTimer_ += kDt;
	const float windup = Scaled(kSpinWindup);
	const Vector3 center = worldTransform_.translation_;

	if (stateTimer_ < windup) {
		// 予告: 足元に赤い円。中の円がふくらんで、満ちたら攻撃
		const float t = stateTimer_ / windup;
		SetTelegraphCircle(0, center, kSpinRadius, 0.3f + 0.1f * std::sin(stateTimer_ * 20.0f));
		SetTelegraphCircle(1, center, kSpinRadius * t, 0.55f);
		// 力をためて小さくなる
		const float squash = 1.0f - 0.25f * std::sin(t * kPi * 0.5f);
		worldTransform_.scale_ = {2.0f / squash, 2.0f * squash, 2.0f / squash};
		return;
	}

	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};
	worldTransform_.rotation_.y += 0.5f;

	if (!actionDone_) {
		actionDone_ = true;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossSpin);
		if (gameScene_) {
			gameScene_->AddCameraShake(0.3f, 0.3f);
		}
		if (player && DistanceTo(player->GetWorldPosition()) <= kSpinRadius + kPlayerRadius) {
			if (player->TakeDamage(kSpinDamage)) {
				player->RequestKnockbackFrom(worldTransform_.translation_);
			}
		}
	}
	// 回転中は円が残って、はじけるように消える
	const float t = (stateTimer_ - windup) / kSpinTime;
	SetTelegraphCircle(0, center, kSpinRadius, 0.5f * (1.0f - std::clamp(t, 0.0f, 1.0f)));

	if (stateTimer_ >= windup + kSpinTime) {
		recoverTime_ = kSpinRecover;
		behaviorRequest_ = Behavior::kRecover;
	}
}

// ---- 突進 ----
void BossEnemy::UpdateCharge(Player* player) {
	stateTimer_ += kDt;
	const float windup = Scaled(kChargeWindup);

	if (stateTimer_ < windup) {
		// 前半は、プレイヤーを追って向きを変える。後半は向きが固定される(避ける合図)
		const float t = stateTimer_ / windup;
		if (t < kChargeLockRatio && player) {
			FaceTo(player->GetWorldPosition());
			chargeDir_ = {std::sin(worldTransform_.rotation_.y), 0.0f, std::cos(worldTransform_.rotation_.y)};
		}
		const bool locked = t >= kChargeLockRatio;
		const float alpha = locked ? 0.45f + 0.2f * std::sin(stateTimer_ * 40.0f) : 0.25f + 0.1f * std::sin(stateTimer_ * 12.0f);
		SetTelegraphLine(0, worldTransform_.translation_, chargeDir_, kChargeLength, kChargeWidth, alpha);
		// 姿勢を低くして、ぷるぷる震える
		const float shake = locked ? std::sin(stateTimer_ * 60.0f) * 0.05f : 0.0f;
		worldTransform_.scale_ = {2.2f + shake, 1.6f, 2.4f};
		return;
	}

	worldTransform_.scale_ = {1.9f, 2.0f, 2.3f};
	const float dashT = stateTimer_ - windup;
	if (!actionDone_) {
		actionDone_ = true;
		if (gameScene_) {
			gameScene_->AddCameraShake(0.2f, 0.25f);
		}
	}
	worldTransform_.translation_.x += chargeDir_.x * kChargeSpeed;
	worldTransform_.translation_.z += chargeDir_.z * kChargeSpeed;
	worldTransform_.translation_.y = std::abs(std::sin(dashT * 18.0f)) * 0.25f;

	if (dashT >= kChargeDash) {
		recoverTime_ = kChargeRecover;
		behaviorRequest_ = Behavior::kRecover;
	}
}

// ---- ジャンプ叩きつけ ----
void BossEnemy::UpdateSlam(Player* player) {
	stateTimer_ += kDt;
	const float windup = Scaled(kSlamWindup);

	if (stateTimer_ < windup) {
		// 予告: 着地点に赤い円。満ちたら飛び込んでくる
		const float t = stateTimer_ / windup;
		SetTelegraphCircle(0, targetPos_, kSlamRadius, 0.3f + 0.1f * std::sin(stateTimer_ * 16.0f));
		SetTelegraphCircle(1, targetPos_, kSlamRadius * t, 0.5f);
		// しゃがんで力をためる
		const float squash = 1.0f - 0.35f * std::sin(t * kPi * 0.5f);
		worldTransform_.scale_ = {2.0f / std::sqrt(squash), 2.0f * squash, 2.0f / std::sqrt(squash)};
		return;
	}

	const float jumpT = (stateTimer_ - windup) / kSlamJump;
	if (jumpT < 1.0f) {
		// 空中を飛んで着地点へ向かう
		const float u = std::clamp(jumpT, 0.0f, 1.0f);
		worldTransform_.translation_.x = startPos_.x + (targetPos_.x - startPos_.x) * u;
		worldTransform_.translation_.z = startPos_.z + (targetPos_.z - startPos_.z) * u;
		worldTransform_.translation_.y = std::sin(u * kPi) * 6.0f;
		SetTelegraphCircle(0, targetPos_, kSlamRadius, 0.6f);
		SetTelegraphCircle(1, targetPos_, kSlamRadius, 0.25f);
		return;
	}

	// 着地
	if (!actionDone_) {
		actionDone_ = true;
		worldTransform_.translation_ = targetPos_;
		worldTransform_.translation_.y = 0.0f;
		shockTimer_ = kShockTime;
		shockCenter_ = targetPos_;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossSlam);
		if (gameScene_) {
			gameScene_->AddCameraShake(0.7f, 0.45f);
		}
		if (player && DistanceTo(player->GetWorldPosition()) <= kSlamRadius + kPlayerRadius) {
			if (player->TakeDamage(kSlamDamage)) {
				player->RequestKnockbackFrom(worldTransform_.translation_);
			}
		}
		// 怒り状態は、衝撃で全方向に弾が飛ぶ
		if (enraged_) {
			const int n = 10;
			for (int i = 0; i < n; ++i) {
				const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(n);
				SpawnBullet(worldTransform_.translation_, {std::sin(a), 0.0f, std::cos(a)});
			}
		}
	}
	// 着地でつぶれる
	const float land = std::clamp((stateTimer_ - windup - kSlamJump) / 0.2f, 0.0f, 1.0f);
	const float squash = 0.7f + 0.3f * land;
	worldTransform_.scale_ = {2.0f / std::sqrt(squash), 2.0f * squash, 2.0f / std::sqrt(squash)};

	// 着地して少し止まってから、隙の状態へ
	if (stateTimer_ >= windup + kSlamJump + 0.25f) {
		recoverTime_ = kSlamRecover;
		behaviorRequest_ = Behavior::kRecover;
	}
}

// ---- ミルク弾 ----
void BossEnemy::UpdateShoot(Player* player) {
	stateTimer_ += kDt;
	const float windup = Scaled(kShootWindup);
	const int totalVolleys = enraged_ ? 4 : 3;

	if (player) {
		FaceTo(player->GetWorldPosition());
	}

	if (stateTimer_ < windup) {
		// 予告: プレイヤーのほうへ細い赤い帯。体がのけぞる
		const float t = stateTimer_ / windup;
		if (player) {
			const Vector3 pPos = player->GetWorldPosition();
			Vector3 dir = {pPos.x - worldTransform_.translation_.x, 0.0f, pPos.z - worldTransform_.translation_.z};
			const float len = std::sqrt(dir.x * dir.x + dir.z * dir.z);
			if (len > 0.001f) {
				dir = {dir.x / len, 0.0f, dir.z / len};
				SetTelegraphLine(0, worldTransform_.translation_, dir, 16.0f, 0.8f, 0.2f + 0.2f * t);
			}
		}
		worldTransform_.rotation_.x = -0.4f * std::sin(t * kPi * 0.5f);
		worldTransform_.scale_ = {2.0f, 2.0f + 0.3f * t, 2.0f};
		return;
	}

	const float shootT = stateTimer_ - windup;
	// 一定間隔で、扇形に撃つ
	if (volleyCount_ < totalVolleys && shootT >= kShootInterval * static_cast<float>(volleyCount_)) {
		FireVolley(player);
		++volleyCount_;
		worldTransform_.scale_ = {2.3f, 1.7f, 2.3f}; // 撃つ反動
	} else {
		worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};
	}

	if (volleyCount_ >= totalVolleys && shootT >= kShootInterval * static_cast<float>(totalVolleys - 1) + 0.4f) {
		recoverTime_ = 0.7f;
		behaviorRequest_ = Behavior::kRecover;
	}
}

void BossEnemy::FireVolley(Player* player) {
	if (!player) {
		return;
	}
	const Vector3 pPos = player->GetWorldPosition();
	const float baseAngle = std::atan2(pPos.x - worldTransform_.translation_.x, pPos.z - worldTransform_.translation_.z);

	SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossShoot);
	const int n = enraged_ ? 7 : 5;
	const float arc = (enraged_ ? 100.0f : 70.0f) * kPi / 180.0f;
	for (int i = 0; i < n; ++i) {
		const float a = baseAngle + (static_cast<float>(i) - static_cast<float>(n - 1) * 0.5f) * arc / static_cast<float>(n - 1);
		SpawnBullet(worldTransform_.translation_, {std::sin(a), 0.0f, std::cos(a)});
	}
	if (gameScene_) {
		gameScene_->AddCameraShake(0.12f, 0.12f);
	}
}

void BossEnemy::SpawnBullet(const Vector3& position, const Vector3& direction) {
	if (!modelBullet_ || bullets_.size() >= kMaxBullets) {
		return;
	}
	auto bullet = std::make_unique<Bullet>();
	bullet->worldTransform.Initialize();
	bullet->worldTransform.scale_ = {1.0f, 1.0f, 1.0f};
	bullet->worldTransform.translation_ = {position.x + direction.x * 1.6f, 1.2f, position.z + direction.z * 1.6f};
	bullet->velocity = {direction.x * kBulletSpeed, 0.0f, direction.z * kBulletSpeed};
	bullet->life = kBulletLife;
	bullets_.push_back(std::move(bullet));
}

void BossEnemy::UpdateBullets(Player* player) {
	for (auto& bullet : bullets_) {
		bullet->life -= kDt;
		if (bullet->life <= 0.0f) {
			bullet->dead = true;
			continue;
		}
		bullet->worldTransform.translation_.x += bullet->velocity.x;
		bullet->worldTransform.translation_.z += bullet->velocity.z;
		bullet->worldTransform.rotation_.y += 0.2f;

		if (player) {
			const Vector3 pPos = player->GetWorldPosition();
			const float dx = pPos.x - bullet->worldTransform.translation_.x;
			const float dz = pPos.z - bullet->worldTransform.translation_.z;
			if (std::sqrt(dx * dx + dz * dz) < kBulletRadius + kPlayerRadius * 0.6f) {
				// 無敵中でも弾は消える(重ねて当たってもダメージは1回だけ)
				player->TakeDamage(kBulletDamage);
				bullet->dead = true;
				continue;
			}
		}
		bullet->worldTransform.matWorld_ = MakeAffineMatrix(bullet->worldTransform.scale_, bullet->worldTransform.rotation_, bullet->worldTransform.translation_);
		bullet->worldTransform.TransferMatrix();
	}
	bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(), [](const std::unique_ptr<Bullet>& b) { return b->dead; }), bullets_.end());
}

// ---- 攻撃後の隙(ここが攻撃のチャンス) ----
void BossEnemy::UpdateRecover() {
	stateTimer_ += kDt;
	// 息切れして、少し傾く
	worldTransform_.rotation_.x = 0.15f * std::sin(stateTimer_ * 12.0f);
	if (stateTimer_ >= recoverTime_) {
		worldTransform_.rotation_.x = 0.0f;
		behaviorRequest_ = Behavior::kWait;
	}
}

void BossEnemy::UpdateDeath() {
	stateTimer_ += kDt;
	worldTransform_.rotation_.y += 0.4f;

	if (stateTimer_ >= 2.0f) {
		isDead_ = true;
	}
}

// =========================================================
// 予告の設定
// =========================================================
void BossEnemy::SetTelegraphCircle(int slot, const Vector3& center, float radius, float alpha) {
	TelegraphSlot& t = telegraphs_[static_cast<size_t>(slot)];
	t.active = true;
	t.isLine = false;
	t.position = center;
	t.sizeA = radius;
	t.alpha = std::clamp(alpha, 0.0f, 1.0f);
}

void BossEnemy::SetTelegraphLine(int slot, const Vector3& origin, const Vector3& dir, float length, float width, float alpha) {
	TelegraphSlot& t = telegraphs_[static_cast<size_t>(slot)];
	t.active = true;
	t.isLine = true;
	t.position = origin;
	t.direction = dir;
	t.sizeA = length;
	t.sizeB = width;
	t.alpha = std::clamp(alpha, 0.0f, 1.0f);
}

// =========================================================
// ダメージ
// =========================================================

// プレイヤーに接触したら大ダメージ(無敵時間はPlayer側で管理)。当たったときは、ボスから離れる方向へ飛ばす
void BossEnemy::OnCollision(Player* player) {
	if (player && player->TakeDamage(2)) {
		player->RequestKnockbackFrom(worldTransform_.translation_);
	}
}

void BossEnemy::TakeDamage(int damage) {
	if (!CanBeHit() || invincibleTimer_ > 0.0f) {
		return;
	}

	hp_ -= damage;
	invincibleTimer_ = kInvincibleDuration;

	// HPが半分を切ったら怒り状態になる(予告が短く、弾が多くなる)
	if (!enraged_ && hp_ > 0 && hp_ * 2 <= maxHp_) {
		enraged_ = true;
		SoundManager::GetInstance()->PlaySE(SoundManager::SE::kBossRoar);
		if (gameScene_) {
			gameScene_->AddCameraShake(0.6f, 0.6f);
		}
	}

	if (hp_ <= 0) {
		hp_ = 0;
		behaviorRequest_ = Behavior::kDeath;
	}
}

// =========================================================
// 描画
// =========================================================
void BossEnemy::Draw() {
	if (isDead_)
		return;

	Model::PreDraw();
	model_->Draw(worldTransform_, *camera_);

	// ミルク弾
	if (modelBullet_) {
		for (auto& bullet : bullets_) {
			modelBullet_->Draw(bullet->worldTransform, *camera_);
		}
	}

	// 赤い予告(半透明)
	for (TelegraphSlot& slot : telegraphs_) {
		if (!slot.active) {
			continue;
		}
		Model* model = slot.isLine ? modelLine_ : modelCircle_;
		if (!model) {
			continue;
		}
		if (slot.isLine) {
			slot.worldTransform.scale_ = {slot.sizeB, 1.0f, slot.sizeA};
			slot.worldTransform.rotation_ = {0.0f, std::atan2(slot.direction.x, slot.direction.z), 0.0f};
		} else {
			slot.worldTransform.scale_ = {slot.sizeA, 1.0f, slot.sizeA};
			slot.worldTransform.rotation_ = {0.0f, 0.0f, 0.0f};
		}
		slot.worldTransform.translation_ = {slot.position.x, FieldGround::kPlayGroundY + 0.05f, slot.position.z}; // 地面の少し上
		slot.worldTransform.matWorld_ = MakeAffineMatrix(slot.worldTransform.scale_, slot.worldTransform.rotation_, slot.worldTransform.translation_);
		slot.worldTransform.TransferMatrix();
		slot.color.SetColor({1.0f, 1.0f, 1.0f, slot.alpha});
		model->Draw(slot.worldTransform, *camera_, &slot.color);
	}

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
