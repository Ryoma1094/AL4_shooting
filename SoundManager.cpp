#include "SoundManager.h"
#include <algorithm>
#include <random>

using namespace KamataEngine;

SoundManager* SoundManager::GetInstance() {
	static SoundManager instance;
	return &instance;
}

void SoundManager::LoadSE(SE se, std::initializer_list<const char*> files, float volume, float minInterval) {
	SEData& data = se_[static_cast<size_t>(se)];
	for (const char* file : files) {
		data.handles.push_back(Audio::GetInstance()->LoadWave(file));
	}
	data.volume = volume;
	data.minInterval = minInterval;
}

void SoundManager::Initialize() {
	if (initialized_) {
		return;
	}
	initialized_ = true;
	Audio* audio = Audio::GetInstance();

	// ---- BGM(曲ごとに音量をそろえてある) ----
	bgm_[static_cast<size_t>(BGM::kTitle)] = {audio->LoadWave("sounds/bgm_title.wav"), 0.85f};
	bgm_[static_cast<size_t>(BGM::kPlay)] = {audio->LoadWave("sounds/bgm_play.wav"), 0.75f};
	bgm_[static_cast<size_t>(BGM::kBoss)] = {audio->LoadWave("sounds/bgm_boss.wav"), 0.55f};
	bgm_[static_cast<size_t>(BGM::kResult)] = {audio->LoadWave("sounds/bgm_result.wav"), 0.9f};

	// ---- 効果音(読み込む音, 音量, 連打の制限) ----
	LoadSE(SE::kShot, {"sounds/se_shot_0.wav", "sounds/se_shot_1.wav", "sounds/se_shot_2.wav"}, 0.35f, 0.05f);
	LoadSE(SE::kHit, {"sounds/se_hit_0.wav", "sounds/se_hit_1.wav", "sounds/se_hit_2.wav"}, 0.5f, 0.04f);
	LoadSE(SE::kEnemyDie, {"sounds/se_enemy_die.wav"}, 0.55f, 0.05f);
	LoadSE(SE::kPlayerDamage, {"sounds/se_player_damage.wav"}, 0.9f, 0.1f);
	LoadSE(SE::kHeal, {"sounds/se_heal.wav"}, 0.7f, 0.1f);
	LoadSE(SE::kLevelUp, {"sounds/se_levelup.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kSelect, {"sounds/se_select.wav"}, 0.6f, 0.03f);
	LoadSE(SE::kDecide, {"sounds/se_decide.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kTitleStart, {"sounds/se_title_start.wav"}, 0.9f, 0.1f);
	LoadSE(SE::kWaveStart, {"sounds/se_wave_start.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kBossWarning, {"sounds/se_boss_warning.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kWarn, {"sounds/se_warn.wav"}, 0.6f, 0.1f);
	LoadSE(SE::kBossSlam, {"sounds/se_boss_slam.wav"}, 1.0f, 0.1f);
	LoadSE(SE::kBossCharge, {"sounds/se_boss_charge.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kBossShoot, {"sounds/se_boss_shoot.wav"}, 0.6f, 0.08f);
	LoadSE(SE::kBossSpin, {"sounds/se_boss_spin.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kBossRoar, {"sounds/se_boss_roar.wav"}, 0.9f, 0.1f);
	LoadSE(SE::kBossDie, {"sounds/se_boss_die.wav"}, 1.0f, 0.1f);
	LoadSE(SE::kGameOver, {"sounds/se_gameover.wav"}, 0.8f, 0.1f);
	LoadSE(SE::kNewRecord, {"sounds/se_new_record.wav"}, 0.9f, 0.1f);
	LoadSE(SE::kRush, {"sounds/se_rush.wav"}, 0.45f, 0.1f);
}

void SoundManager::Update(float deltaTime) {
	time_ += deltaTime;
	Audio* audio = Audio::GetInstance();

	// 新しく流れ始めたBGMは、だんだん大きくする
	if (currentBgm_ >= 0 && currentLevel_ < 1.0f) {
		currentLevel_ = (std::min)(currentLevel_ + fadeInRate_ * deltaTime, 1.0f);
		const BGMData& data = bgm_[static_cast<size_t>(currentBgm_)];
		audio->SetVolume(currentVoice_, data.volume * bgmMaster_ * currentLevel_);
	}

	// 止めかけのBGMは、だんだん小さくして、聞こえなくなったら止める
	for (FadingVoice& f : fading_) {
		f.level -= f.rate * deltaTime;
		if (f.level <= 0.0f) {
			audio->StopWave(f.voice);
		} else {
			audio->SetVolume(f.voice, f.baseVolume * bgmMaster_ * f.level);
		}
	}
	fading_.erase(std::remove_if(fading_.begin(), fading_.end(), [](const FadingVoice& f) { return f.level <= 0.0f; }), fading_.end());
}

void SoundManager::StopBGM(float fadeTime) {
	if (currentBgm_ < 0) {
		return;
	}
	const BGMData& data = bgm_[static_cast<size_t>(currentBgm_)];
	if (fadeTime <= 0.0f) {
		Audio::GetInstance()->StopWave(currentVoice_);
	} else {
		FadingVoice f;
		f.voice = currentVoice_;
		f.level = currentLevel_;
		f.rate = (std::max)(currentLevel_, 0.01f) / fadeTime;
		f.baseVolume = data.volume;
		fading_.push_back(f);
	}
	currentBgm_ = -1;
	currentVoice_ = 0;
}

void SoundManager::PlayBGM(BGM bgm, float fadeTime) {
	const int index = static_cast<int>(bgm);
	if (currentBgm_ == index) {
		return;
	}
	StopBGM(fadeTime);

	const BGMData& data = bgm_[static_cast<size_t>(index)];
	currentBgm_ = index;
	currentLevel_ = fadeTime > 0.0f ? 0.0f : 1.0f;
	fadeInRate_ = fadeTime > 0.0f ? 1.0f / fadeTime : 1.0f;
	currentVoice_ = Audio::GetInstance()->PlayWave(data.handle, true, data.volume * bgmMaster_ * currentLevel_);
}

void SoundManager::PlaySE(SE se, float volumeScale) {
	SEData& data = se_[static_cast<size_t>(se)];
	if (data.handles.empty()) {
		return;
	}
	// 連打しすぎて音が割れないように、短い間隔では鳴らさない
	if (time_ - data.lastTime < data.minInterval) {
		return;
	}
	data.lastTime = time_;

	static std::mt19937 rng{std::random_device{}()};
	std::uniform_int_distribution<size_t> pick(0, data.handles.size() - 1);
	Audio::GetInstance()->PlayWave(data.handles[pick(rng)], false, data.volume * seMaster_ * volumeScale);
}
