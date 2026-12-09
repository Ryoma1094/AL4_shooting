#pragma once
#include "BossEnemy.h"
#include "CameraController.h"
#include "DeathParticles.h"
#include "Enemy.h"
#include "Fade.h"
#include "FieldGround.h"
#include "HitEffect.h"
#include "Hud.h"
#include "KamataEngine.h"
#include "MyMatrix4x4.h"
#include "Player.h"
#include "Skydome.h"
#include "WaveManager.h"
#include <array>
#include <functional>
#include <list>
#include <string>
#include <vector>

class GameScene {
public:
	~GameScene();

	void Initialize();
	void Update();
	void Draw();

	// エフェクトを生成
	void CreateHitEffect(const KamataEngine::Vector3& position);

	// 画面を揺らす(power: 揺れの大きさ, duration: 秒)。強い揺れが優先される
	void AddCameraShake(float power, float duration);

	// シーンのフェーズ
	enum class Phase {
		kFadeIn,  // フェードイン
		kPlay,    // ゲームプレイ
		kLevelUp, // レベルアップ選択(ゲーム停止)
		kDeath,   // デス演出
		kResult,  // リザルト表示(タイム・スコア)
		kFadeOut, // フェードアウト
	};

	// シーン終了判定
	bool IsFinished() const { return finished_; }

private:
	void CheckAllColisions();
	void ChangePhase();

	// 敵をプレイヤーの周囲(円周上)にランダム生成。種類と強さは spawn で指定する
	void SpawnEnemy(const WaveManager::Spawn& spawn);
	// ボスをプレイヤーの周囲に出現させる(何体目かに合わせてHPが増える)
	void SpawnBoss();
	// 倒した敵のスコアを加算する(ウェーブが進むほど倍率が上がる)
	void AddKillScore(int basePoints);
	// ゲームオーバー後のリザルトを表示する
	void StartResult();
	// レベルアップ選択肢を作ってフェーズを切り替える
	void StartLevelUp();

	// --- レベルアップ画面(Spriteで表示) ---
	void InitializeLevelUpUI(); // 画像の読み込みとスプライトの生成
	void UpdateLevelUpUI();     // 入力と見た目の更新
	void DrawLevelUpUI();       // 描画
	void CloseLevelUp();        // 選択肢のスプライトを片付けてプレイに戻る

	// --- ウェーブ表示(Spriteで表示) ---
	void InitializeWaveUI(); // 画像の読み込み
	void StartWaveBanner();  // 「WAVE n」を作り直して、画面中央に表示し始める
	void UpdateWaveUI();     // バナーのフェード
	void DrawWaveUI();       // バナーと、画面上部の「WAVE n」を描画

	// --- 被ダメージの演出 ---
	void InitializeDamageEffect();
	void UpdateDamageEffect(); // 毎フレーム呼ぶ。HPが減ったかを見て演出を始める
	void DrawDamageEffect();   // 画面の赤いフチ・赤いフラッシュ
	void ApplyCameraShake();   // カメラのビューを揺らす

	int prevPlayerHp_ = 0;
	float damageFlashTimer_ = 0.0f; // 赤いフラッシュの残り時間(秒)
	float lowHpPulse_ = 0.0f;       // HPが少ないときの赤いフチの点滅
	float shakePower_ = 0.0f;
	float shakeTimer_ = 0.0f;
	float shakeDuration_ = 0.0f;
	KamataEngine::Sprite* damageFlash_ = nullptr;    // 画面全体の赤
	KamataEngine::Sprite* damageVignette_ = nullptr; // 画面のフチだけ赤い画像
	KamataEngine::Model* modelGround_ = nullptr;     // 地面
	FieldGround ground_;
	KamataEngine::Model* modelBossBullet_ = nullptr;
	KamataEngine::Model* modelTelegraphCircle_ = nullptr;
	KamataEngine::Model* modelTelegraphLine_ = nullptr;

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
	KamataEngine::Model* modelBananaShot_ = nullptr; // 飛ばすバナナ
	KamataEngine::Model* modelBananaPeel_ = nullptr; // 周りを回るバナナの皮
	KamataEngine::Model* modelEnemyTank_ = nullptr;  // 紙パックオレ
	KamataEngine::Model* modelEnemyRush_ = nullptr;  // いちごオレ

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

	// --- ローグライク要素 ---
	struct LevelUpChoice {
		std::string label;           // 名前(デバッグ用)
		std::function<void()> apply; // 選んだときの処理
		uint32_t nameTexture = 0;    // 名前と説明の画像
		int level = 0;               // 選んだあとの武器レベル(0なら丸を表示しない)
	};
	std::vector<LevelUpChoice> choices_;
	int selectedChoice_ = 0;    // 今カーソルがある選択肢
	float levelUpTimer_ = 0.0f; // レベルアップ画面を開いてからの時間(秒)

	// レベルアップ画面のテクスチャ
	uint32_t texWhite_ = 0;
	uint32_t texTitle_ = 0;
	uint32_t texHint_ = 0;
	uint32_t texCard_ = 0;
	uint32_t texCursor_ = 0;
	uint32_t texPip_ = 0;
	std::array<uint32_t, 3> texKeys_{};
	uint32_t texUpBoomerang_ = 0;
	uint32_t texUpPeel_ = 0;
	uint32_t texNewPeel_ = 0;
	uint32_t texHeal_ = 0;

	// レベルアップ画面のスプライト
	KamataEngine::Sprite* uiOverlay_ = nullptr; // 画面を暗くする
	KamataEngine::Sprite* uiTitle_ = nullptr;   // LEVEL UP!
	KamataEngine::Sprite* uiHint_ = nullptr;    // 操作の説明
	KamataEngine::Sprite* uiCursor_ = nullptr;  // 選択中の枠
	std::array<KamataEngine::Sprite*, 3> uiCards_{};
	std::array<KamataEngine::Sprite*, 3> uiKeys_{};
	std::array<KamataEngine::Sprite*, 3> uiNames_{}; // 選択肢ごとに作り直す
	std::array<std::array<KamataEngine::Sprite*, Weapon::kMaxLevel>, 3> uiPips_{};

	int killCount_ = 0;      // 現在のレベルでの撃破数
	int playerLevel_ = 1;    // プレイヤーレベル
	int nextLevelKills_ = 5; // 次のレベルアップに必要な撃破数

	// --- ウェーブ ---
	WaveManager waveManager_;
	uint32_t texWaveLabel_ = 0;
	std::array<uint32_t, 10> texDigits_{};
	std::vector<KamataEngine::Sprite*> waveBanner_; // 画面中央の大きな「WAVE n」
	std::vector<KamataEngine::Sprite*> waveHud_;    // 画面上部の小さな「WAVE n」

	// --- ボス / HUD / スコア ---
	Hud hud_;                   // プレイヤーHP・ボスHP・タイム・スコア、リザルト
	uint32_t texBossWarn_ = 0;  // 「BOSS WAVE!」の画像
	int bossIndex_ = 0;         // 今いるボスが何体目か
	float playTime_ = 0.0f;     // プレイ時間(秒)。レベルアップ選択中は進まない
	int score_ = 0;             // スコア
	int bestScore_ = 0;         // ベストスコア(ファイルに保存される)
	bool showResult_ = false;   // リザルトを表示中か
	float bannerTimer_ = -1.0f; // バナーを出してからの時間(秒)。マイナスなら非表示
};
