#include "WaveManager.h"
#include <algorithm>
#include <numeric>

void WaveManager::Initialize() {
	wave_ = 1;
	waveTimer_ = 0.0f;
	spawnTimer_ = 0.0f;
	intermission_ = true;
	waveStarted_ = true; // WAVE 1 の表示を出す
	bossSpawnRequested_ = false;
}

WaveManager::WaveData WaveManager::GetWaveData(int wave) const {
	// ここを書き換えると、ウェーブごとの敵の出方を調整できる
	static const WaveData kTable[] = {
	    // 時間   間隔   数  {ふつう,ミニ,紙パック,いちご}  HP倍率  速さ倍率
	    {25.0f, 1.20f, 1, {1, 0, 0, 0}, 1.00f, 1.00f}, // WAVE 1: ふつうの敵だけ
	    {30.0f, 1.00f, 1, {3, 2, 0, 0}, 1.10f, 1.00f}, // WAVE 2: ミニオレが登場
	    {30.0f, 0.90f, 2, {3, 3, 1, 0}, 1.20f, 1.05f}, // WAVE 3: 紙パックオレが登場
	    {35.0f, 0.80f, 2, {3, 3, 2, 1}, 1.40f, 1.05f}, // WAVE 4: いちごオレが登場
	    {35.0f, 0.80f, 3, {2, 4, 2, 2}, 1.60f, 1.10f}, // WAVE 5
	    {40.0f, 0.70f, 3, {2, 4, 3, 3}, 1.90f, 1.15f}, // WAVE 6
	};
	const int tableSize = static_cast<int>(sizeof(kTable) / sizeof(kTable[0]));

	if (wave <= tableSize) {
		return kTable[wave - 1];
	}

	// 表より先のウェーブは、最後のウェーブをもとに少しずつ強くしていく
	const int extra = wave - tableSize;
	WaveData data = kTable[tableSize - 1];
	data.spawnInterval = (std::max)(0.35f, data.spawnInterval - 0.04f * static_cast<float>(extra));
	data.batch = (std::min)(6, data.batch + extra / 2);
	data.hpScale = data.hpScale + 0.3f * static_cast<float>(extra);
	data.speedScale = (std::min)(1.25f, data.speedScale + 0.03f * static_cast<float>(extra));
	return data;
}

Enemy::Type WaveManager::PickType(const WaveData& data) {
	const int total = std::accumulate(data.weights.begin(), data.weights.end(), 0);
	if (total <= 0) {
		return Enemy::Type::kNormal;
	}

	std::uniform_int_distribution<int> dist(0, total - 1);
	int value = dist(rng_);
	for (size_t i = 0; i < data.weights.size(); ++i) {
		if (value < data.weights[i]) {
			return static_cast<Enemy::Type>(i);
		}
		value -= data.weights[i];
	}
	return Enemy::Type::kNormal;
}

void WaveManager::Update(float dt, std::vector<Spawn>& spawns) {
	// 休憩中は敵を出さない
	if (intermission_) {
		waveTimer_ += dt;
		if (waveTimer_ >= kIntermissionTime) {
			intermission_ = false;
			waveTimer_ = 0.0f;
			spawnTimer_ = 0.0f;
			if (IsBossWave(wave_)) {
				bossSpawnRequested_ = true; // ボスのウェーブが始まった
			}
		}
		return;
	}

	const WaveData data = GetWaveData(wave_);
	waveTimer_ += dt;

	// 敵の出現
	spawnTimer_ -= dt;
	if (spawnTimer_ <= 0.0f) {
		for (int i = 0; i < data.batch; ++i) {
			Spawn spawn;
			spawn.type = PickType(data);
			spawn.hpScale = data.hpScale;
			spawn.speedScale = data.speedScale;
			spawns.push_back(spawn);
		}
		// ボスのウェーブは、ざこ敵の出現を少しゆるめる
		spawnTimer_ = data.spawnInterval * (IsBossWave(wave_) ? 1.5f : 1.0f);
	}

	// ウェーブの終了 → 休憩 → 次のウェーブ
	if (waveTimer_ >= data.duration) {
		++wave_;
		intermission_ = true;
		waveTimer_ = 0.0f;
		waveStarted_ = true;
	}
}
