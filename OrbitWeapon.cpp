#include "OrbitWeapon.h"
#include "BossEnemy.h"
#include "Enemy.h"
#include "MyMatrix4x4.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

namespace {
constexpr float kDt = 1.0f / 60.0f;
constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
} // namespace

OrbitWeapon::OrbitWeapon(Model* model, Camera* camera) : model_(model), camera_(camera) {
	for (WorldTransform& wt : blades_) {
		wt.Initialize();
		wt.scale_ = {1.2f, 1.2f, 1.2f};
	}
	ApplyLevelStats();
}

void OrbitWeapon::ApplyLevelStats() {
	count_ = (std::min)(1 + level_, kMaxBlades);                    // 2〜6本
	damage_ = 1 + level_ / 3;                                       // 1,1,2,2,2
	radius_ = 3.0f + 0.3f * static_cast<float>(level_ - 1);         // 3.0 → 4.2
	rotateSpeed_ = 0.05f + 0.005f * static_cast<float>(level_ - 1); // 少しずつ速く
}

void OrbitWeapon::Update(const WeaponContext& ctx) {
	angle_ += rotateSpeed_;
	if (angle_ > kTwoPi) {
		angle_ -= kTwoPi;
	}

	// ヒットクールタイムを進める
	for (auto it = hitCooldowns_.begin(); it != hitCooldowns_.end();) {
		it->second -= kDt;
		if (it->second <= 0.0f) {
			it = hitCooldowns_.erase(it);
		} else {
			++it;
		}
	}

	bossHitCooldown_ = (std::max)(0.0f, bossHitCooldown_ - kDt);

	for (int i = 0; i < count_; ++i) {
		float a = angle_ + kTwoPi * static_cast<float>(i) / static_cast<float>(count_);

		WorldTransform& wt = blades_[i];
		wt.translation_ = {ctx.playerPos.x + std::cos(a) * radius_, ctx.playerPos.y, ctx.playerPos.z + std::sin(a) * radius_};
		wt.rotation_.y = angle_ * 4.0f + static_cast<float>(i); // 皮をくるくる回す
		wt.matWorld_ = MakeAffineMatrix(wt.scale_, wt.rotation_, wt.translation_);
		wt.TransferMatrix();

		// ボスとの当たり判定(連続ヒットしないようにクールタイムを入れる)
		if (ctx.boss && ctx.boss->CanBeHit() && bossHitCooldown_ <= 0.0f && CircleHitBoss(ctx.boss, wt.translation_, kBladeRadius)) {
			DamageBoss(ctx, ctx.boss, wt.translation_, damage_);
			bossHitCooldown_ = kHitInterval;
		}

		if (!ctx.enemies) {
			continue;
		}
		for (Enemy* enemy : *ctx.enemies) {
			if (!enemy->CanBeHit()) {
				continue;
			}
			if (hitCooldowns_.count(enemy) > 0) {
				continue;
			}
			if (CircleHit(enemy, wt.translation_, kBladeRadius)) {
				DamageEnemy(ctx, enemy, wt.translation_, damage_);
				hitCooldowns_[enemy] = kHitInterval;
			}
		}
	}
}

void OrbitWeapon::Draw() {
	Model::PreDraw();
	for (int i = 0; i < count_; ++i) {
		model_->Draw(blades_[i], *camera_);
	}
	Model::PostDraw();
}
