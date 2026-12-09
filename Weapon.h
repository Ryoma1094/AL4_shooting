#pragma once
#include "KamataEngine.h"
#include <list>

class Enemy;
class BossEnemy;
class GameScene;

// 武器が毎フレーム受け取る情報
struct WeaponContext {
	KamataEngine::Vector3 playerPos{};
	KamataEngine::Vector3 facing{0.0f, 0.0f, 1.0f};
	std::list<Enemy*>* enemies = nullptr;
	BossEnemy* boss = nullptr; // ボス(いなければ nullptr)
	GameScene* scene = nullptr;
};

// すべての武器の基底クラス
class Weapon {
public:
	static constexpr int kMaxLevel = 5;

	virtual ~Weapon() = default;

	virtual void Update(const WeaponContext& ctx) = 0;
	virtual void Draw() = 0;
	virtual const char* GetName() const = 0;

	int GetLevel() const { return level_; }
	bool IsMaxLevel() const { return level_ >= kMaxLevel; }
	void LevelUp() {
		if (!IsMaxLevel()) {
			level_++;
			OnLevelUp();
		}
	}

protected:
	virtual void OnLevelUp() = 0;

	// プレイヤーに最も近い(攻撃可能な)敵を探す
	static Enemy* FindNearestEnemy(const WeaponContext& ctx, float maxRange);
	// X・Z平面での円と敵の当たり判定
	static bool CircleHit(Enemy* enemy, const KamataEngine::Vector3& pos, float radius);
	// ダメージを与えてヒットエフェクトを出す
	static void DamageEnemy(const WeaponContext& ctx, Enemy* enemy, const KamataEngine::Vector3& hitPos, int damage);

	// 敵とボスのうち、プレイヤーに最も近い(攻撃可能な)相手の位置を探す。見つからなければ false
	static bool FindNearestTarget(const WeaponContext& ctx, float maxRange, KamataEngine::Vector3& outPosition);
	// ボスとの当たり判定(X・Z平面)
	static bool CircleHitBoss(BossEnemy* boss, const KamataEngine::Vector3& pos, float radius);
	// ボスにダメージを与えてヒットエフェクトを出す
	static void DamageBoss(const WeaponContext& ctx, BossEnemy* boss, const KamataEngine::Vector3& hitPos, int damage);

	int level_ = 1;
};
