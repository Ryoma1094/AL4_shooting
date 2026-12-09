#pragma once
#include "KamataEngine.h"
#include <array>
#include <memory>
#include <vector>

class GameScene;
class Player;

// ボス。「近づく」だけでなく、予告つきの攻撃を使い分ける
//   ・ジャンプ叩きつけ(Slam)  : プレイヤーの位置に赤い円が出て、少し後にボスが飛び込んでくる
//   ・ミルク弾(Shoot)         : 扇形に弾を撃つ。数回に分けて撃ってくる
//   ・突進(Charge)            : 赤い帯で突進の通り道を予告してから、まっすぐ突っ込む
//   ・回転攻撃(Spin)          : 近づかれると、赤い円の範囲を回転して吹き飛ばす
// HPが半分を切ると「怒り状態」になり、予告が短く・弾が多くなる
class BossEnemy {
public:
	enum class Behavior {
		kUnknown = -1,
		kSpawn,
		kWait,
		kApproach,
		kSpin,
		kCharge,
		kSlam,
		kShoot,
		kRecover,
		kDeath,
	};

	struct AABB {
		KamataEngine::Vector3 min;
		KamataEngine::Vector3 max;
	};

	// maxHp: ボスの最大HP(出現させるときに、何体目のボスかに合わせて決める)
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position, int maxHp = 150);

	// 攻撃の演出に使うモデル(弾・赤い円・赤い帯)。Initialize のあとに呼ぶ
	void SetEffectModels(KamataEngine::Model* bullet, KamataEngine::Model* telegraphCircle, KamataEngine::Model* telegraphLine);

	void Update(Player* player);
	void Draw();

	AABB GetAABB();
	KamataEngine::Vector3 GetWorldPosition();

	bool IsDead() const { return isDead_; }
	bool IsCollisionDisabled() const { return isCollisionDisabled_; }

	// 武器などから攻撃を受けられる状態か(出現演出中と死亡演出中は false)
	bool CanBeHit() const { return !isCollisionDisabled_ && behavior_ != Behavior::kDeath && behavior_ != Behavior::kSpawn && behaviorRequest_ != Behavior::kDeath; }

	// 武器の当たり判定用の半径(X・Z平面)
	float GetRadius() const { return kWidth * 0.5f; }

	// ダメージを受ける(怯まずに戦い続ける)。HPが0以下になると死亡演出へ移行する
	void TakeDamage(int damage);

	void SetGameScene(GameScene* gameScene) { gameScene_ = gameScene; }
	void OnCollision(Player* player);

	int GetHp() const { return hp_; }
	int GetMaxHp() const { return maxHp_; }
	bool IsEnraged() const { return enraged_; }

private:
	// ミルク弾
	struct Bullet {
		KamataEngine::WorldTransform worldTransform;
		KamataEngine::Vector3 velocity;
		float life = 0.0f;
		bool dead = false;
	};

	// 赤い予告表示1つぶん(WorldTransformは1回の描画ごとに別のものが必要)
	static constexpr int kTelegraphSlots = 4;
	struct TelegraphSlot {
		KamataEngine::WorldTransform worldTransform;
		KamataEngine::ObjectColor color;
		bool active = false; // このフレームに表示するか
		bool isLine = false;
		KamataEngine::Vector3 position = {};
		KamataEngine::Vector3 direction = {};
		float sizeA = 0.0f; // 円: 半径 / 帯: 長さ
		float sizeB = 0.0f; // 帯: 幅
		float alpha = 0.0f;
	};

private:
	void ChangeBehavior(Behavior next, Player* player);
	void ChooseNextAction(Player* player);

	void UpdateSpawn();
	void UpdateWait(Player* player);
	void UpdateApproach(Player* player);
	void UpdateSpin(Player* player);
	void UpdateCharge(Player* player);
	void UpdateSlam(Player* player);
	void UpdateShoot(Player* player);
	void UpdateRecover();
	void UpdateDeath();

	void UpdateBullets(Player* player);
	void FireVolley(Player* player);
	void SpawnBullet(const KamataEngine::Vector3& position, const KamataEngine::Vector3& direction);

	// プレイヤーの方向へ向く
	void FaceTo(const KamataEngine::Vector3& target);
	float DistanceTo(const KamataEngine::Vector3& target) const;
	// 状態ごとの見た目(体の伸び縮みなど)を元に戻す
	void ResetPose();

	// 予告の設定(このフレームに表示する赤い円・赤い帯)
	void SetTelegraphCircle(int slot, const KamataEngine::Vector3& center, float radius, float alpha);
	void SetTelegraphLine(int slot, const KamataEngine::Vector3& origin, const KamataEngine::Vector3& dir, float length, float width, float alpha);

	float Scaled(float seconds) const { return enraged_ ? seconds * 0.7f : seconds; } // 怒り状態は予告が短い

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Model* modelBullet_ = nullptr;
	KamataEngine::Model* modelCircle_ = nullptr;
	KamataEngine::Model* modelLine_ = nullptr;
	GameScene* gameScene_ = nullptr;

	int maxHp_ = 150;
	int hp_ = 150;
	float invincibleTimer_ = 0.0f;
	static inline const float kInvincibleDuration = 0.08f; // 同じ瞬間に何発も当たりすぎないための短い無敵
	bool enraged_ = false;

	Behavior behavior_ = Behavior::kSpawn;
	Behavior behaviorRequest_ = Behavior::kUnknown;
	Behavior lastAttack_ = Behavior::kUnknown; // 同じ攻撃が続きすぎないように覚えておく
	float stateTimer_ = 0.0f;
	bool actionDone_ = false; // その攻撃の「当たる瞬間」を処理したか
	int volleyCount_ = 0;
	float volleyTimer_ = 0.0f;

	// 攻撃の狙い
	KamataEngine::Vector3 targetPos_ = {}; // 叩きつけの着地点
	KamataEngine::Vector3 startPos_ = {};  // 飛び出す前の位置
	KamataEngine::Vector3 chargeDir_ = {}; // 突進の向き

	// ---- 調整用の値 ----
	static inline const float kApproachSpeed = 0.1f;
	static inline const float kApproachTime = 1.2f;
	static inline const float kWaitTime = 0.5f;

	static inline const float kSlamRadius = 5.5f;
	static inline const float kSlamWindup = 1.0f; // 赤い円が出てから飛び込むまで
	static inline const float kSlamJump = 0.55f;  // 空中にいる時間
	static inline const float kSlamRecover = 0.9f;
	static inline const int kSlamDamage = 2;
	static inline const float kShockTime = 0.35f; // 衝撃波が広がる時間

	static inline const float kShootWindup = 0.7f;
	static inline const float kShootInterval = 0.55f;
	static inline const float kBulletSpeed = 0.2f;
	static inline const float kBulletLife = 4.0f;
	static inline const float kBulletRadius = 0.5f;
	static inline const int kBulletDamage = 1;
	static inline const size_t kMaxBullets = 80;

	static inline const float kChargeWindup = 1.0f;     // 赤い帯が出てから走り出すまで
	static inline const float kChargeLockRatio = 0.65f; // 予告の何割まではプレイヤーを追って向きを変えるか
	static inline const float kChargeDash = 0.8f;
	static inline const float kChargeSpeed = 0.38f;
	static inline const float kChargeRecover = 0.9f;
	static inline const float kChargeLength = 22.0f;
	static inline const float kChargeWidth = 3.4f;

	static inline const float kSpinRadius = 5.0f;
	static inline const float kSpinWindup = 0.65f;
	static inline const float kSpinTime = 0.5f;
	static inline const float kSpinRecover = 0.5f;
	static inline const int kSpinDamage = 1;
	static inline const float kNearDistance = 5.0f;

	float recoverTime_ = 0.8f; // いまの硬直(隙)の長さ

	static inline const float kWidth = 2.5f;
	static inline const float kHeight = 2.5f;
	static inline const float kPlayerRadius = 0.5f;

	std::vector<std::unique_ptr<Bullet>> bullets_;
	std::array<TelegraphSlot, kTelegraphSlots> telegraphs_;

	// 叩きつけの衝撃波(広がる赤い輪)
	float shockTimer_ = 0.0f;
	KamataEngine::Vector3 shockCenter_ = {};

	bool isDead_ = false;
	bool isCollisionDisabled_ = false;
};
