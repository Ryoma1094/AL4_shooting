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

	// 敵の種類
	enum class Type {
		kNormal, // バナナオレ: ふつうの敵
		kMini,   // ミニオレ: 小さくて速いが、HPが低い
		kTank,   // 紙パックオレ: 大きくて遅い。HPが高く、接触ダメージも大きい
		kRusher, // いちごオレ: 立ち止まって震えたあと、まっすぐ突進してくる
	};

	struct AABB {
		KamataEngine::Vector3 min;
		KamataEngine::Vector3 max;
	};

	// type と、ウェーブによる強化倍率(HPと速さ)を指定して初期化する
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position, Type type = Type::kNormal, float hpScale = 1.0f, float speedScale = 1.0f);
	void Update(Player* player);
	void Draw();

	AABB GetAABB();
	KamataEngine::Vector3 GetWorldPosition();

	bool IsDead() const { return isDead_; }
	bool IsCollisionDisabled() const { return isCollisionDisabled_; }

	// 武器などから攻撃を受けられる状態か(死亡演出に入る直前も含めて false)
	bool CanBeHit() const { return !isCollisionDisabled_ && behavior_ != Behavior::kDeath && behaviorRequest_ != Behavior::kDeath; }

	// 武器の当たり判定用の半径(見た目よりやや大きめにして、武器が当たりやすくする)
	float GetRadius() const { return kHitRadius * scale_; }

	// プレイヤーに触れたときのダメージ
	int GetContactDamage() const { return contactDamage_; }

	Type GetType() const { return type_; }

	// 倒したときの基本スコア
	int GetScoreValue() const;

	// 倒された瞬間に一度だけ true を返す(スコア加算用)
	bool ConsumeKilled() {
		bool killed = killed_;
		killed_ = false;
		return killed;
	}

	// ダメージを受ける。HPが0以下になると死亡演出へ移行する
	void TakeDamage(int damage);

	void SetGameScene(GameScene* gameScene) { gameScene_ = gameScene; }
	void OnCollision(Player* player);

private:
	void BehaviorWalkInitialize();
	void BehaviorWalkUpdate(Player* player);

	void BehaviorDeathInitialize();
	void BehaviorDeathUpdate();

	// プレイヤーへの方向(X・Z平面の単位ベクトル)を求める。重なっているときは false
	bool GetDirectionToPlayer(Player* player, float& dirX, float& dirZ);
	// プレイヤーに向かって歩く
	void ChaseMove(Player* player, float speed);
	// いちごオレ専用: 追いかける → 震える → 突進 を繰り返す
	void UpdateRush(Player* player);

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Model* model_ = nullptr;

	// 種類ごとのステータス(Initializeで設定される)
	Type type_ = Type::kNormal;
	float scale_ = 1.0f;      // 見た目と当たり判定の大きさの倍率
	float speed_ = 0.08f;     // 歩く速さ(1フレーム)
	float speedScale_ = 1.0f; // ウェーブによる速さの倍率
	int contactDamage_ = 1;

	static inline const float kWalkMotionAngleStart = -10.0f;
	static inline const float kWalkMotionAngleEnd = 10.0f;
	static inline const float kWalkMotionTime = 2.0f;
	float walkTimer_ = 0.0f;

	// 接触ダメージ用の当たり判定サイズ(scale_ 倍される)
	static inline const float kWidth = 1.0f;
	static inline const float kHeight = 1.4f;
	static inline const float kDepth = 1.0f;

	// 武器が当たる範囲の半径(X・Z平面。scale_ 倍される)
	static inline const float kHitRadius = 0.6f;

	int hp_ = 3;

	bool isDead_ = false;
	bool isCollisionDisabled_ = false;
	bool killed_ = false; // 倒された瞬間のお知らせ(ConsumeKilledで消える)

	Behavior behavior_ = Behavior::kWalk;
	Behavior behaviorRequest_ = Behavior::kUnknown;

	float deathTimer_ = 0.0f;
	static inline const float kDeathDuration = 1.0f;

	// いちごオレの突進
	enum class RushState {
		kChase,  // 歩いて近づく
		kWindup, // その場で震える(突進の予告)
		kDash,   // まっすぐ突進
	};
	RushState rushState_ = RushState::kChase;
	float rushTimer_ = 0.0f;
	float rushDirX_ = 0.0f;
	float rushDirZ_ = 1.0f;
	static inline const float kRushChaseTime = 2.0f;  // 追いかける時間(秒)
	static inline const float kRushWindupTime = 0.6f; // 震える時間(秒)
	static inline const float kRushDashTime = 0.8f;   // 突進する時間(秒)
	static inline const float kRushSpeed = 0.28f;     // 突進の速さ(1フレーム)

	GameScene* gameScene_ = nullptr;
};
