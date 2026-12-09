#include "ProjectileWeapon.h"
#include "BossEnemy.h"
#include "Enemy.h"
#include "MyMatrix4x4.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

namespace {
constexpr float kDt = 1.0f / 60.0f;
constexpr float kBulletSpin = 0.4f; // バナナがくるくる回る速さ(1フレームのラジアン)
} // namespace

ProjectileWeapon::ProjectileWeapon(Model* model, Camera* camera) : model_(model), camera_(camera) { ApplyLevelStats(); }

void ProjectileWeapon::ApplyLevelStats() {
	cooldown_ = 1.0f - 0.1f * static_cast<float>(level_ - 1); // 1.0 → 0.6
	damage_ = 1 + level_ / 3;                                 // 1,1,2,2,2
	count_ = 1 + level_ / 2;                                  // 1,2,2,3,3
	pierce_ = (level_ - 1) / 2;                               // 0,0,1,1,2
}

void ProjectileWeapon::Update(const WeaponContext& ctx) {
	// --- 発射 ---
	timer_ -= kDt;
	if (timer_ <= 0.0f) {
		Vector3 targetPosition{};
		if (FindNearestTarget(ctx, kRange, targetPosition)) {
			Fire(ctx, targetPosition);
			timer_ = cooldown_;
		}
	}

	// --- 弾の更新 ---
	for (Bullet& b : bullets_) {
		b.wt.translation_.x += b.velocity.x;
		b.wt.translation_.z += b.velocity.z;
		b.life -= kDt;
		b.wt.rotation_.y += kBulletSpin; // ブーメランのように回転させる

		if (ctx.enemies) {
			for (Enemy* enemy : *ctx.enemies) {
				if (!enemy->CanBeHit()) {
					continue;
				}
				if (std::find(b.hitEnemies.begin(), b.hitEnemies.end(), enemy) != b.hitEnemies.end()) {
					continue;
				}
				if (!CircleHit(enemy, b.wt.translation_, kBulletRadius)) {
					continue;
				}

				DamageEnemy(ctx, enemy, b.wt.translation_, damage_);
				b.hitEnemies.push_back(enemy);

				// 貫通数を使い切ったら消える
				if (b.pierceLeft-- <= 0) {
					b.life = 0.0f;
					break;
				}
			}
		}

		// ボスとの当たり判定
		if (b.life > 0.0f && !b.hitBoss && ctx.boss && ctx.boss->CanBeHit() && CircleHitBoss(ctx.boss, b.wt.translation_, kBulletRadius)) {
			DamageBoss(ctx, ctx.boss, b.wt.translation_, damage_);
			b.hitBoss = true;
			if (b.pierceLeft-- <= 0) {
				b.life = 0.0f;
			}
		}

		b.wt.matWorld_ = MakeAffineMatrix(b.wt.scale_, b.wt.rotation_, b.wt.translation_);
		b.wt.TransferMatrix();
	}

	bullets_.remove_if([](const Bullet& b) { return b.life <= 0.0f; });
}

void ProjectileWeapon::Fire(const WeaponContext& ctx, const Vector3& targetPosition) {
	float baseAngle = std::atan2(targetPosition.x - ctx.playerPos.x, targetPosition.z - ctx.playerPos.z);
	SoundManager::GetInstance()->PlaySE(SoundManager::SE::kShot);

	for (int i = 0; i < count_; ++i) {
		float offset = (static_cast<float>(i) - (count_ - 1) * 0.5f) * kSpreadAngle;
		float a = baseAngle + offset;

		bullets_.emplace_back();
		Bullet& b = bullets_.back();
		b.wt.Initialize();
		b.wt.translation_ = ctx.playerPos;
		b.wt.scale_ = {0.8f, 0.8f, 0.8f};
		b.wt.rotation_.y = a;
		b.velocity = {std::sin(a) * kBulletSpeed, 0.0f, std::cos(a) * kBulletSpeed};
		b.life = kBulletLife;
		b.pierceLeft = pierce_;
	}
}

void ProjectileWeapon::Draw() {
	if (bullets_.empty()) {
		return;
	}
	Model::PreDraw();
	for (Bullet& b : bullets_) {
		model_->Draw(b.wt, *camera_);
	}
	Model::PostDraw();
}