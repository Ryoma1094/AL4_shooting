#pragma once
#include "KamataEngine.h"
#include "Weapon.h"
#include <algorithm>
#include <list>
#include <memory>
#include <vector>

class Enemy;
class BossEnemy;
class GameScene;

class Player {
public:
	// プレイヤーの振る舞い
	enum class Behavior {
		kUnknown,
		kRoot,
		kAttack,
		kKnockback,
	};

	// 攻撃の各フェーズ
	enum class AttackPhase {
		kCharge,
		kDash,
		kRecoil,
	};

	// ノックバックの各フェーズ
	enum class KnockbackPhase {
		kBlow,
		kStance,
	};

	// 初期化・更新・描画
	void Initialize(KamataEngine::Model* model, KamataEngine::Model* modelAttack, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);
	void Update();
	void Draw();

	void BehaviorRootInitialize();
	void BehaviorAttackInitialize();
	void BehaviorKnockbackInitialize();

	void BehaviorRootUpdate();
	void BehaviorAttackUpdate();
	void BehaviorKnockbackUpdate();

	// 外部からノックバックを発生させる
	void RequestKnockback() { isKnockbackRequested_ = true; }
	// 攻撃してきた相手の位置から、離れる向きへ弾き飛ばす
	void RequestKnockbackFrom(const KamataEngine::Vector3& sourcePosition);

	// ---- 武器 ----
	void AddWeapon(std::unique_ptr<Weapon> weapon) { weapons_.push_back(std::move(weapon)); }
	const std::vector<std::unique_ptr<Weapon>>& GetWeapons() const { return weapons_; }
	void UpdateWeapons(std::list<Enemy*>& enemies, BossEnemy* boss, GameScene* scene);
	void DrawWeapons();

	// ---- HP ----
	// ダメージを受けたら true(無敵時間中や死亡後は false)
	bool TakeDamage(int damage);
	float GetInvincibleTimer() const { return invincibleTimer_; }
	void Heal(int amount) { hp_ = (std::min)(hp_ + amount, kMaxHP); }
	int GetHP() const { return hp_; }
	int GetMaxHP() const { return kMaxHP; }

	// ゲッター
	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }
	const KamataEngine::Vector3& GetVelocity() const { return velocity_; }

	// 衝突時コールバック
	void OnCollision(const Enemy* enemy);

	enum class LRDirection {
		kRight,
		kLeft,
	};

	bool IsRight() const { return lrDirection_ == LRDirection::kRight; }
	bool IsDead() const { return isDead_; }
	bool IsAttack() const { return behavior_ == Behavior::kAttack; }

	KamataEngine::Vector3 GetWorldPosition();

	struct AABB {
		KamataEngine::Vector3 min;
		KamataEngine::Vector3 max;
	};
	AABB GetAABB();

private:
	// WASDとゲームパッドの左スティックからX・Z方向の移動量を作る
	void Move();
	void UpdateRotation();
	void UpdateMatrix();

private:
	Behavior behavior_ = Behavior::kRoot;
	Behavior behaviorRequest_ = Behavior::kUnknown;

	bool isKnockbackRequested_ = false;
	bool useKnockbackDirection_ = false;            // 弾き飛ばす向きを外から指定されたか
	KamataEngine::Vector3 knockbackDirection_ = {}; // 弾き飛ばす向き(X・Z、長さ1)
	bool isDead_ = false;

	// 武器
	std::vector<std::unique_ptr<Weapon>> weapons_;

	// HPと無敵時間
	static inline const int kMaxHP = 5;
	int hp_ = kMaxHP;
	float invincibleTimer_ = 0.0f;
	static inline const float kInvincibleTime = 1.0f;

	AttackPhase attackPhase_ = AttackPhase::kCharge;
	uint32_t attackParameter_ = 0;

	KnockbackPhase knockbackPhase_ = KnockbackPhase::kBlow;
	uint32_t knockbackParameter_ = 0;
	static inline const uint32_t kBlowTime = 10;
	static inline const uint32_t kStanceTime = 15;
	static inline const float kKnockbackVelocity = 0.4f;

	static inline const uint32_t kChargeTime = 15;
	static inline const uint32_t kDashTime = 10;
	static inline const uint32_t kRecoilTime = 15;
	static inline const float kAttackVelocity = 0.6f;

	KamataEngine::Model* model_ = nullptr;
	KamataEngine::WorldTransform worldTransform_;

	KamataEngine::Model* modelAttack_ = nullptr;
	KamataEngine::WorldTransform worldTransformAttack_;

	KamataEngine::Camera* camera_ = nullptr;

	// 1フレームあたりの移動量。Y方向は使用せず、X・Zだけを動かす
	KamataEngine::Vector3 velocity_ = {};

	// プレイヤーが最後に移動した方向
	KamataEngine::Vector3 facingDirection_ = {1.0f, 0.0f, 0.0f};
	LRDirection lrDirection_ = LRDirection::kRight;

	float turnFirstRotationY_ = 0.0f;
	float targetRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	static inline const float kTimeTurn = 0.3f;

	static inline const float kMoveSpeed = 0.15f;
	static inline const float kStickDeadZone = 0.15f;

	// 当たり判定サイズ
	static inline const float kWidth = 0.6f;
	static inline const float kHeight = 1.2f;
	static inline const float kDepth = 0.6f;
};
