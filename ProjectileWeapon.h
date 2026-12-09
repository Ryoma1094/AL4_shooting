#pragma once
#include "Weapon.h"
#include <list>
#include <vector>

// 最も近い敵へ自動で弾を撃つ武器
class ProjectileWeapon : public Weapon {
public:
	ProjectileWeapon(KamataEngine::Model* model, KamataEngine::Camera* camera);

	void Update(const WeaponContext& ctx) override;
	void Draw() override;
	const char* GetName() const override { return "バナナブーメラン"; }

protected:
	void OnLevelUp() override { ApplyLevelStats(); }

private:
	struct Bullet {
		KamataEngine::WorldTransform wt;
		KamataEngine::Vector3 velocity{};
		float life = 0.0f;
		int pierceLeft = 0;
		bool hitBoss = false;           // ボスに当たったか(二重ヒット防止)
		std::vector<Enemy*> hitEnemies; // 同じ敵に二重ヒットしないための記録
	};

	void ApplyLevelStats();
	void Fire(const WeaponContext& ctx, const KamataEngine::Vector3& targetPosition);

	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	std::list<Bullet> bullets_;

	// レベルで変わるステータス
	float cooldown_ = 1.0f;
	int damage_ = 1;
	int count_ = 1;  // 一度に撃つ数
	int pierce_ = 0; // 貫通数

	float timer_ = 0.0f;

	static inline const float kRange = 25.0f;      // 索敵範囲
	static inline const float kBulletSpeed = 0.8f; // 1フレームの速度
	static inline const float kBulletLife = 2.0f;  // 弾の寿命(秒)
	static inline const float kBulletRadius = 0.5f;
	static inline const float kSpreadAngle = 0.25f; // 複数発のときの角度差
};
