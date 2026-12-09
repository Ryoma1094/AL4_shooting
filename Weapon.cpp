#include "Weapon.h"
#include "BossEnemy.h"
#include "Enemy.h"
#include "GameScene.h"
#include "SoundManager.h"

using namespace KamataEngine;

Enemy* Weapon::FindNearestEnemy(const WeaponContext& ctx, float maxRange) {
	if (!ctx.enemies) {
		return nullptr;
	}

	Enemy* nearest = nullptr;
	float bestDistSq = maxRange * maxRange;

	for (Enemy* enemy : *ctx.enemies) {
		if (!enemy->CanBeHit()) {
			continue;
		}
		Vector3 p = enemy->GetWorldPosition();
		float dx = p.x - ctx.playerPos.x;
		float dz = p.z - ctx.playerPos.z;
		float distSq = dx * dx + dz * dz;
		if (distSq < bestDistSq) {
			bestDistSq = distSq;
			nearest = enemy;
		}
	}
	return nearest;
}

bool Weapon::CircleHit(Enemy* enemy, const Vector3& pos, float radius) {
	Vector3 p = enemy->GetWorldPosition();
	float dx = p.x - pos.x;
	float dz = p.z - pos.z;
	float r = radius + enemy->GetRadius();
	return dx * dx + dz * dz <= r * r;
}

void Weapon::DamageEnemy(const WeaponContext& ctx, Enemy* enemy, const Vector3& hitPos, int damage) {
	enemy->TakeDamage(damage);
	SoundManager::GetInstance()->PlaySE(SoundManager::SE::kHit);
	if (ctx.scene) {
		ctx.scene->CreateHitEffect(hitPos);
	}
}

bool Weapon::FindNearestTarget(const WeaponContext& ctx, float maxRange, Vector3& outPosition) {
	bool found = false;
	float bestDistSq = maxRange * maxRange;

	if (ctx.enemies) {
		for (Enemy* enemy : *ctx.enemies) {
			if (!enemy->CanBeHit()) {
				continue;
			}
			Vector3 p = enemy->GetWorldPosition();
			float dx = p.x - ctx.playerPos.x;
			float dz = p.z - ctx.playerPos.z;
			float distSq = dx * dx + dz * dz;
			if (distSq < bestDistSq) {
				bestDistSq = distSq;
				outPosition = p;
				found = true;
			}
		}
	}

	// ボスも狙う対象に入れる
	if (ctx.boss && ctx.boss->CanBeHit()) {
		Vector3 p = ctx.boss->GetWorldPosition();
		float dx = p.x - ctx.playerPos.x;
		float dz = p.z - ctx.playerPos.z;
		float distSq = dx * dx + dz * dz;
		if (distSq < bestDistSq) {
			outPosition = p;
			found = true;
		}
	}

	return found;
}

bool Weapon::CircleHitBoss(BossEnemy* boss, const Vector3& pos, float radius) {
	Vector3 p = boss->GetWorldPosition();
	float dx = p.x - pos.x;
	float dz = p.z - pos.z;
	float r = radius + boss->GetRadius();
	return dx * dx + dz * dz <= r * r;
}

void Weapon::DamageBoss(const WeaponContext& ctx, BossEnemy* boss, const Vector3& hitPos, int damage) {
	boss->TakeDamage(damage);
	SoundManager::GetInstance()->PlaySE(SoundManager::SE::kHit, 0.7f);
	if (ctx.scene) {
		ctx.scene->CreateHitEffect(hitPos);
	}
}
