#pragma once
#include "KamataEngine.h"
#include <array>
#include <cstdint>
#include <vector>

// BGMと効果音(SE)をまとめて鳴らす。どこからでも SoundManager::GetInstance()->PlaySE(...) で使える。
// 音のファイルは Resources/sounds/ に置く
class SoundManager {
public:
	enum class BGM { kTitle, kPlay, kBoss, kResult, kCount };

	enum class SE {
		kShot,         // バナナを投げる
		kHit,          // 武器が敵に当たる
		kEnemyDie,     // 敵を倒す
		kPlayerDamage, // プレイヤーがダメージを受ける
		kHeal,         // HP回復
		kLevelUp,      // レベルアップ
		kSelect,       // カーソル移動
		kDecide,       // 決定
		kTitleStart,   // タイトルでゲーム開始
		kWaveStart,    // ウェーブ開始
		kBossWarning,  // ボスのウェーブ開始(サイレン)
		kWarn,         // ボスの攻撃予告
		kBossSlam,     // ボスの叩きつけ
		kBossCharge,   // ボスの突進
		kBossShoot,    // ボスの弾
		kBossSpin,     // ボスの回転攻撃
		kBossRoar,     // ボスが怒り状態になる
		kBossDie,      // ボス撃破
		kGameOver,     // ゲームオーバー
		kNewRecord,    // ハイスコア更新
		kRush,         // 突進する敵の予告
		kCount
	};

	static SoundManager* GetInstance();

	// 音の読み込み(何回呼んでも、読み込みは最初の1回だけ)
	void Initialize();

	// 毎フレーム呼ぶ(BGMのフェードと、SEの連打制限のため)
	void Update(float deltaTime);

	// BGMを流す。いま流れているBGMは、fadeTime 秒かけて小さくして止める。同じBGMなら何もしない
	void PlayBGM(BGM bgm, float fadeTime = 0.6f);
	void StopBGM(float fadeTime = 0.6f);

	// 効果音を鳴らす。volumeScale で、その場だけ音量を変えられる
	void PlaySE(SE se, float volumeScale = 1.0f);

	// 全体の音量(0〜1)
	void SetBGMVolume(float volume) { bgmMaster_ = volume; }
	void SetSEVolume(float volume) { seMaster_ = volume; }

private:
	SoundManager() = default;

	struct SEData {
		std::vector<uint32_t> handles; // 同じ効果音の、音程違い(あればランダムに選ぶ)
		float volume = 1.0f;
		float minInterval = 0.0f; // 連続して鳴らせる最短の間隔(秒)
		float lastTime = -100.0f;
	};
	struct BGMData {
		uint32_t handle = 0;
		float volume = 1.0f;
	};
	struct FadingVoice {
		uint32_t voice = 0;
		float level = 1.0f;
		float rate = 1.0f; // 1秒あたりに下げる量
		float baseVolume = 1.0f;
	};

	void LoadSE(SE se, std::initializer_list<const char*> files, float volume, float minInterval);

private:
	bool initialized_ = false;
	float time_ = 0.0f;
	float bgmMaster_ = 0.6f;
	float seMaster_ = 0.8f;

	std::array<SEData, static_cast<size_t>(SE::kCount)> se_;
	std::array<BGMData, static_cast<size_t>(BGM::kCount)> bgm_;

	// いま流れているBGM
	int currentBgm_ = -1;
	uint32_t currentVoice_ = 0;
	float currentLevel_ = 0.0f; // フェードイン用(0 → 1)
	float fadeInRate_ = 1.0f;
	std::vector<FadingVoice> fading_;
};
