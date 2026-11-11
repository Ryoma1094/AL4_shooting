#pragma once
#include "KamataEngine.h"

class GameScene;
class Player;

class Enemy {
public:
	enum class Behavior {
		kUnknown = -1,
		kWalk,
		kDeath,
	};

	struct AABB {
		KamataEngine::Vector3 min;
		KamataEngine::Vector3 max;
	};

	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);
	void Update(Player* player);
	void Draw();

	AABB GetAABB();
	KamataEngine::Vector3 GetWorldPosition();

	bool IsDead() const { return isDead_; }
	bool IsCollisionDisabled() const { return isCollisionDisabled_; }

	void SetGameScene(GameScene* gameScene) { gameScene_ = gameScene; }
	void OnCollision(Player* player);

private:
	void BehaviorWalkInitialize();
	void BehaviorWalkUpdate(Player* player);

	void BehaviorDeathInitialize();
	void BehaviorDeathUpdate();

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Model* model_ = nullptr;

	static inline const float kWalkSpeed = 0.05f;

	static inline const float kWalkMotionAngleStart = -10.0f;
	static inline const float kWalkMotionAngleEnd = 10.0f;
	static inline const float kWalkMotionTime = 2.0f;
	float walkTimer_ = 0.0f;

	static inline const float kWidth = 1.5f;
	static inline const float kHeight = 1.5f;
	static inline const float kDepth = 1.5f;

	bool isDead_ = false;
	bool isCollisionDisabled_ = false;

	Behavior behavior_ = Behavior::kWalk;
	Behavior behaviorRequest_ = Behavior::kUnknown;

	float deathTimer_ = 0.0f;
	static inline const float kDeathDuration = 1.0f;

	GameScene* gameScene_ = nullptr;
};