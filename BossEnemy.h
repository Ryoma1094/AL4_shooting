#pragma once
#include "KamataEngine.h"

class GameScene;
class Player;

class BossEnemy {
public:
	enum class Behavior {
		kUnknown = -1,
		kSpawn,
		kWait,
		kApproach,
		kBlowAway,
		kCharge,
		kDamaged,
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
	bool IsCollisionDisabled() const { return isCollisionDisabled_ || invincibleTimer_ > 0.0f; }

	void SetGameScene(GameScene* gameScene) { gameScene_ = gameScene; }
	void OnCollision(Player* player);

	int GetHp() const { return hp_; }
	int GetMaxHp() const { return kMaxHp; }

private:
	void BehaviorSpawnInitialize();
	void BehaviorSpawnUpdate();

	void BehaviorWaitInitialize();
	void BehaviorWaitUpdate(Player* player);

	void BehaviorApproachInitialize();
	void BehaviorApproachUpdate(Player* player);

	void BehaviorBlowAwayInitialize();
	void BehaviorBlowAwayUpdate(Player* player);

	void BehaviorChargeInitialize(Player* player);
	void BehaviorChargeUpdate();

	void BehaviorDamagedInitialize();
	void BehaviorDamagedUpdate();

	void BehaviorDeathInitialize();
	void BehaviorDeathUpdate();

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Model* model_ = nullptr;
	GameScene* gameScene_ = nullptr;

	static inline const int kMaxHp = 8;
	int hp_ = kMaxHp;
	float invincibleTimer_ = 0.0f;
	static inline const float kInvincibleDuration = 0.5f;

	Behavior behavior_ = Behavior::kSpawn;
	Behavior behaviorRequest_ = Behavior::kUnknown;
	float stateTimer_ = 0.0f;

	float nearTimer_ = 0.0f;
	static inline const float kNearDistance = 3.5f;
	static inline const float kBlowAwayTime = 1.5f;
	static inline const float kFarDistance = 15.0f;

	float chargeTargetX_ = 0.0f;
	float chargeTargetZ_ = 0.0f;
	KamataEngine::Vector3 chargeDir_ = {};

	static inline const float kApproachSpeed = 0.08f;
	static inline const float kChargeSpeed = 0.35f;
	static inline const float kWidth = 2.5f;
	static inline const float kHeight = 2.5f;

	bool isDead_ = false;
	bool isCollisionDisabled_ = false;
};