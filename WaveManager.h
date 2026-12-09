#pragma once
#include "Enemy.h"
#include <array>
#include <random>
#include <vector>

// ウェーブ(出現する敵の種類と強さ、出現のペース)を管理するクラス
//   - 各ウェーブは一定時間続き、終わると少し休憩してから次のウェーブが始まる
//   - ウェーブが進むほど、敵の種類が増え、HPと速さの倍率が上がる
class WaveManager {
public:
	// 1体ぶんの出現指示
	struct Spawn {
		Enemy::Type type = Enemy::Type::kNormal;
		float hpScale = 1.0f;    // HPの倍率
		float speedScale = 1.0f; // 速さの倍率
	};

	void Initialize();

	// dt秒だけ進める。このあいだに出現させる敵を spawns に追加する
	void Update(float dt, std::vector<Spawn>& spawns);

	int GetWave() const { return wave_; }

	// ボスが出るウェーブか(5ウェーブごと)
	static bool IsBossWave(int wave) { return wave > 0 && wave % kBossInterval == 0; }
	// ボスを出すタイミングで一度だけ true を返す
	bool ConsumeBossSpawn() {
		bool requested = bossSpawnRequested_;
		bossSpawnRequested_ = false;
		return requested;
	}
	// 何体目のボスか(1, 2, 3...)
	int GetBossIndex() const { return wave_ / kBossInterval; }
	// 休憩中(敵が出ない時間)か
	bool IsIntermission() const { return intermission_; }
	// ウェーブが始まった直後に一度だけ true を返す(WAVE表示を出すきっかけ用)
	bool ConsumeWaveStarted() {
		bool started = waveStarted_;
		waveStarted_ = false;
		return started;
	}

private:
	struct WaveData {
		float duration;             // ウェーブの長さ(秒)
		float spawnInterval;        // 出現の間隔(秒)
		int batch;                  // 一度に出す数
		std::array<int, 4> weights; // 出現の比率(ふつう, ミニ, 紙パック, いちご)
		float hpScale;              // HPの倍率
		float speedScale;           // 速さの倍率
	};

	WaveData GetWaveData(int wave) const;
	Enemy::Type PickType(const WaveData& data);

	int wave_ = 1;
	float waveTimer_ = 0.0f; // ウェーブ(または休憩)の経過時間
	float spawnTimer_ = 0.0f;
	bool intermission_ = true; // 最初は休憩から始まる
	bool waveStarted_ = true;
	bool bossSpawnRequested_ = false;

	std::mt19937 rng_{std::random_device{}()};

	static inline const float kIntermissionTime = 3.0f; // ウェーブの前の休憩(秒)
	static inline const int kBossInterval = 5;          // 何ウェーブごとにボスが出るか
};
