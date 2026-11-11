#pragma once
#include "BossEnemy.h"
#include "CameraController.h"
#include "DeathParticles.h"
#include "Enemy.h"
#include "Fade.h"
#include "HitEffect.h"
#include "KamataEngine.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include "Skydome.h"
#include <list>

class GameScene {
public:
	~GameScene();

	void Initialize();
	void Update();
	void Draw();

	// エフェクトを生成
	void CreateHitEffect(const KamataEngine::Vector3& position);

	// シーンのフェーズ
	enum class Phase {
		kFadeIn,  // フェードイン
		kPlay,    // ゲームプレイ
		kDeath,   // デス演出
		kFadeOut, // フェードアウト
	};

	// シーン終了判定
	bool IsFinished() const { return finished_; }

private:
	void CheckAllColisions();
	void ChangePhase();

	bool isDebugCameraActive_ = false;
	Phase phase_ = Phase::kFadeIn;
	bool finished_ = false; // シーン終了フラグ

	KamataEngine::Model* modelPlayer_ = nullptr;
	KamataEngine::Model* modelPlayerAttack_ = nullptr;
	KamataEngine::Model* modelSkydome_ = nullptr;
	KamataEngine::Model* modelEnemy_ = nullptr;
	KamataEngine::Model* modelBoss_ = nullptr;
	KamataEngine::Model* modelDeathParticles_ = nullptr;
	KamataEngine::Model* modelHitEffect_ = nullptr;

	KamataEngine::Camera camera_;
	Player* player_ = nullptr;
	CameraController* cameraController_ = nullptr;
	KamataEngine::DebugCamera* debugCamera_ = nullptr;
	Skydome* skydome_ = nullptr;

	// Enemyのリスト
	std::list<Enemy*> enemies_;
	// ボス敵
	BossEnemy* bossEnemy_ = nullptr;

	DeathParticles* deathParticles_ = nullptr;

	// ヒットエフェクト
	std::list<HitEffect*> hitEffects_;

	// フェード
	Fade* fade_ = nullptr;

};