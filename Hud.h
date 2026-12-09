#pragma once
#include "KamataEngine.h"
#include "NumberDisplay.h"
#include <array>
#include <string>

// 毎フレーム渡す、HUDに表示する内容
struct HudData {
	int playerHp = 0;
	int playerMaxHp = 0;
	float playTime = 0.0f; // 経過時間(秒)
	int score = 0;
	bool showBoss = false; // ボスがいるか
	int bossHp = 0;
	int bossMaxHp = 1;
};

// 画面に表示するHUD(プレイヤーHP・ボスHP・タイム・スコア)とリザルト画面
class Hud {
public:
	Hud() = default;
	~Hud();
	Hud(const Hud&) = delete;
	Hud& operator=(const Hud&) = delete;

	void Initialize();

	// --- プレイ中の表示 ---
	void Update(const HudData& data);
	void Draw();

	// --- リザルト(ゲームオーバー)画面 ---
	void StartResult(float playTime, int wave, int score, int bestScore, bool newRecord);
	void UpdateResult();
	void DrawResult();
	// 表示直後の誤入力を防ぐため、少し経ってから true になる
	bool IsResultReady() const { return resultTimer_ >= 0.6f; }

	// プレイヤーがダメージを受けたときに呼ぶ(ハートが揺れて、失ったハートが赤く光る)。remainingHp: 受けたあとのHP
	void NotifyDamage(int remainingHp);

	// 秒を「MM:SS」にする
	static std::string FormatTime(float seconds);

private:
	KamataEngine::Sprite* MakeSprite(
	    uint32_t texture, const KamataEngine::Vector2& position, const KamataEngine::Vector2& size, const KamataEngine::Vector2& anchor = {0.5f, 0.5f},
	    const KamataEngine::Vector4& color = {1.0f, 1.0f, 1.0f, 1.0f});

private:
	static constexpr int kMaxHearts = 10;
	static constexpr int kResultRows = 4;

	// 数字の画像(0〜9と「:」)
	std::array<uint32_t, 11> glyphs_{};

	// --- プレイ中 ---
	std::array<KamataEngine::Sprite*, kMaxHearts> heartsFull_{};
	std::array<KamataEngine::Sprite*, kMaxHearts> heartsEmpty_{};
	int playerHp_ = 0;
	int playerMaxHp_ = 0;
	float heartShakeTimer_ = 0.0f; // ハートが揺れている残り時間
	int lostHeartIndex_ = -1;      // 直前に失ったハート
	float heartTime_ = 0.0f;       // HPが少ないときの鼓動用

	KamataEngine::Sprite* labelTime_ = nullptr;
	KamataEngine::Sprite* labelScore_ = nullptr;
	NumberDisplay timeDisplay_;
	NumberDisplay scoreDisplay_;

	KamataEngine::Sprite* bossLabel_ = nullptr;
	KamataEngine::Sprite* bossBack_ = nullptr;
	KamataEngine::Sprite* bossFill_ = nullptr;
	KamataEngine::Sprite* bossFrame_ = nullptr;
	bool showBoss_ = false;
	bool bossWasShown_ = false;
	float bossRatio_ = 1.0f; // 表示中のバーの割合(実際のHPにゆっくり追いつく)

	// --- リザルト ---
	KamataEngine::Sprite* resultOverlay_ = nullptr;
	KamataEngine::Sprite* resultTitle_ = nullptr;
	std::array<KamataEngine::Sprite*, kResultRows> resultLabels_{}; // TIME, WAVE, SCORE, BEST
	NumberDisplay resultTime_;
	NumberDisplay resultWave_;
	NumberDisplay resultScore_;
	NumberDisplay resultBest_;
	KamataEngine::Sprite* resultNewRecord_ = nullptr;
	KamataEngine::Sprite* resultHint_ = nullptr;
	bool isNewRecord_ = false;
	float resultTimer_ = 0.0f;
};
