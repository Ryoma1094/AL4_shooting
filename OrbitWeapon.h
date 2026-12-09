#pragma once
#include "Weapon.h"
#include <array>
#include <unordered_map>

// プレイヤーの周りを回るバナナの皮
class OrbitWeapon : public Weapon {
public:
	OrbitWeapon(KamataEngine::Model* model, KamataEngine::Camera* camera);

	void Update(const WeaponContext& ctx) override;
	void Draw() override;
	const char* GetName() const override { return "バナナの皮"; }

protected:
	void OnLevelUp() override { ApplyLevelStats(); }

private:
	void ApplyLevelStats();

	static constexpr int kMaxBlades = 6;

	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	std::array<KamataEngine::WorldTransform, kMaxBlades> blades_;

	// 同じ敵に連続ヒットしないためのクールタイム
	std::unordered_map<Enemy*, float> hitCooldowns_;
	float bossHitCooldown_ = 0.0f; // ボス用のクールタイム

	float angle_ = 0.0f;

	// レベルで変わるステータス
	int count_ = 2;
	int damage_ = 1;
	float radius_ = 3.0f;
	float rotateSpeed_ = 0.05f; // 1フレームあたりのラジアン

	static inline const float kBladeRadius = 0.8f;
	static inline const float kHitInterval = 0.5f; // 同じ敵への再ヒット間隔(秒)
};
