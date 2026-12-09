#include "Hud.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace KamataEngine;

namespace {
// ---------------- レイアウト(ピクセル) ----------------
// プレイヤーHP(ハート)
const float kHeartSize = 40.0f;
const float kHeartX = 40.0f;    // 最初のハートの中心
const float kHeartStep = 46.0f; // ハートの間隔
const float kHeartY = 44.0f;
const float kHeartShakeTime = 0.5f; // ダメージ後にハートが揺れる時間(秒)

// タイムとスコア(画面右上)
const float kLabelX = 1050.0f; // 「TIME」「SCORE」の中心
const float kLabelWidth = 80.0f;
const float kLabelHeight = 30.0f;
const float kNumberRightX = 1255.0f; // 数字の右端
const float kTimeY = 36.0f;
const float kScoreY = 80.0f;
const float kGlyphWidth = 24.0f;
const float kGlyphHeight = 38.0f;

// ボスのHPバー(画面上部の中央)
const float kBossBarCenterX = 640.0f;
const float kBossBarY = 92.0f;
const float kBossBarWidth = 600.0f;
const float kBossBarHeight = 24.0f;
const float kBossFrameWidth = 612.0f;
const float kBossFrameHeight = 36.0f;
const float kBossLabelX = 286.0f;

// リザルト
const float kScreenWidth = 1280.0f;
const float kScreenHeight = 720.0f;
const float kResultTitleY = 120.0f;
const float kResultRowY = 270.0f;   // 最初の行の高さ
const float kResultRowStep = 80.0f; // 行の間隔
const float kResultLabelX = 450.0f;
const float kResultNumberRightX = 850.0f;
const float kResultGlyphWidth = 48.0f;
const float kResultGlyphHeight = 78.0f;
const float kResultNewRecordY = 585.0f;
const float kResultHintY = 668.0f;
} // namespace

Hud::~Hud() {
	for (Sprite* sprite : heartsFull_) {
		delete sprite;
	}
	for (Sprite* sprite : heartsEmpty_) {
		delete sprite;
	}
	delete labelTime_;
	delete labelScore_;
	delete bossLabel_;
	delete bossBack_;
	delete bossFill_;
	delete bossFrame_;
	delete resultOverlay_;
	delete resultTitle_;
	for (Sprite* sprite : resultLabels_) {
		delete sprite;
	}
	delete resultNewRecord_;
	delete resultHint_;
}

Sprite* Hud::MakeSprite(uint32_t texture, const Vector2& position, const Vector2& size, const Vector2& anchor, const Vector4& color) {
	Sprite* sprite = Sprite::Create(texture, position, color, anchor);
	sprite->SetSize(size);
	return sprite;
}

void Hud::Initialize() {
	// 画像は Resources/ui/ に置く
	for (int i = 0; i < 10; ++i) {
		glyphs_[static_cast<size_t>(i)] = TextureManager::Load("ui/digit" + std::to_string(i) + ".png");
	}
	glyphs_[10] = TextureManager::Load("ui/colon.png");

	const uint32_t texWhite = TextureManager::Load("ui/white.png");
	const uint32_t texHeartFull = TextureManager::Load("ui/heart_full.png");
	const uint32_t texHeartEmpty = TextureManager::Load("ui/heart_empty.png");
	const uint32_t texBarFrame = TextureManager::Load("ui/bar_frame.png");
	const uint32_t texLabelTime = TextureManager::Load("ui/label_time.png");
	const uint32_t texLabelScore = TextureManager::Load("ui/label_score.png");
	const uint32_t texLabelBest = TextureManager::Load("ui/label_best.png");
	const uint32_t texLabelWave = TextureManager::Load("ui/wave_label.png");
	const uint32_t texBossLabel = TextureManager::Load("ui/boss_label.png");
	const uint32_t texResultTitle = TextureManager::Load("ui/result_title.png");
	const uint32_t texNewRecord = TextureManager::Load("ui/new_record.png");
	const uint32_t texResultHint = TextureManager::Load("ui/result_hint.png");

	// --- プレイ中 ---
	for (int i = 0; i < kMaxHearts; ++i) {
		const Vector2 position = {kHeartX + kHeartStep * static_cast<float>(i), kHeartY};
		heartsFull_[static_cast<size_t>(i)] = MakeSprite(texHeartFull, position, {kHeartSize, kHeartSize});
		heartsEmpty_[static_cast<size_t>(i)] = MakeSprite(texHeartEmpty, position, {kHeartSize, kHeartSize});
	}

	labelTime_ = MakeSprite(texLabelTime, {kLabelX, kTimeY}, {kLabelWidth, kLabelHeight});
	labelScore_ = MakeSprite(texLabelScore, {kLabelX, kScoreY}, {kLabelWidth, kLabelHeight});
	timeDisplay_.Initialize(glyphs_, 5, {kNumberRightX, kTimeY}, kGlyphWidth, kGlyphHeight, NumberDisplay::Align::kRight);
	scoreDisplay_.Initialize(glyphs_, 8, {kNumberRightX, kScoreY}, kGlyphWidth, kGlyphHeight, NumberDisplay::Align::kRight);
	timeDisplay_.SetText("00:00");
	scoreDisplay_.SetText("0");

	// ボスのHPバー(後ろ → 中身 → 枠 の順に重ねる。中身は左端を基準に伸び縮みする)
	bossLabel_ = MakeSprite(texBossLabel, {kBossLabelX, kBossBarY}, {kLabelWidth * 1.05f, kLabelHeight * 1.05f});
	bossBack_ = MakeSprite(texWhite, {kBossBarCenterX, kBossBarY}, {kBossBarWidth, kBossBarHeight}, {0.5f, 0.5f}, {0.16f, 0.1f, 0.1f, 0.8f});
	bossFill_ = MakeSprite(texWhite, {kBossBarCenterX - kBossBarWidth * 0.5f, kBossBarY}, {kBossBarWidth, kBossBarHeight}, {0.0f, 0.5f}, {0.92f, 0.27f, 0.23f, 1.0f});
	bossFrame_ = MakeSprite(texBarFrame, {kBossBarCenterX, kBossBarY}, {kBossFrameWidth, kBossFrameHeight});

	// --- リザルト ---
	resultOverlay_ = MakeSprite(texWhite, {kScreenWidth * 0.5f, kScreenHeight * 0.5f}, {kScreenWidth, kScreenHeight}, {0.5f, 0.5f}, {0.0f, 0.0f, 0.0f, 0.0f});
	resultTitle_ = MakeSprite(texResultTitle, {kScreenWidth * 0.5f, kResultTitleY}, {760.0f, 150.0f});
	const uint32_t rowTextures[kResultRows] = {texLabelTime, texLabelWave, texLabelScore, texLabelBest};
	for (int i = 0; i < kResultRows; ++i) {
		resultLabels_[static_cast<size_t>(i)] = MakeSprite(rowTextures[i], {kResultLabelX, kResultRowY + kResultRowStep * static_cast<float>(i)}, {168.0f, 63.0f});
	}
	resultTime_.Initialize(glyphs_, 5, {kResultNumberRightX, kResultRowY}, kResultGlyphWidth, kResultGlyphHeight, NumberDisplay::Align::kRight);
	resultWave_.Initialize(glyphs_, 3, {kResultNumberRightX, kResultRowY + kResultRowStep}, kResultGlyphWidth, kResultGlyphHeight, NumberDisplay::Align::kRight);
	resultScore_.Initialize(glyphs_, 8, {kResultNumberRightX, kResultRowY + kResultRowStep * 2.0f}, kResultGlyphWidth, kResultGlyphHeight, NumberDisplay::Align::kRight);
	resultBest_.Initialize(glyphs_, 8, {kResultNumberRightX, kResultRowY + kResultRowStep * 3.0f}, kResultGlyphWidth, kResultGlyphHeight, NumberDisplay::Align::kRight);
	resultNewRecord_ = MakeSprite(texNewRecord, {kScreenWidth * 0.5f, kResultNewRecordY}, {460.0f, 80.0f});
	resultHint_ = MakeSprite(texResultHint, {kScreenWidth * 0.5f, kResultHintY}, {760.0f, 44.0f});

	showBoss_ = false;
	bossWasShown_ = false;
	resultTimer_ = 0.0f;
}

std::string Hud::FormatTime(float seconds) {
	const int total = static_cast<int>((std::max)(seconds, 0.0f));
	const int minutes = (std::min)(total / 60, 99);
	const int secs = total % 60;
	char buffer[16];
	std::snprintf(buffer, sizeof(buffer), "%02d:%02d", minutes, secs);
	return buffer;
}

// =========================================================
// プレイ中
// =========================================================
void Hud::NotifyDamage(int remainingHp) {
	heartShakeTimer_ = kHeartShakeTime;
	lostHeartIndex_ = remainingHp; // 0始まりで、いま空になったハート
}

void Hud::Update(const HudData& data) {
	playerHp_ = data.playerHp;
	playerMaxHp_ = data.playerMaxHp;
	heartShakeTimer_ = (std::max)(heartShakeTimer_ - 1.0f / 60.0f, 0.0f);
	heartTime_ += 1.0f / 60.0f;

	timeDisplay_.SetText(FormatTime(data.playTime));
	scoreDisplay_.SetText(std::to_string(data.score));

	showBoss_ = data.showBoss;
	if (showBoss_) {
		const float target = std::clamp(static_cast<float>(data.bossHp) / static_cast<float>((std::max)(data.bossMaxHp, 1)), 0.0f, 1.0f);
		if (!bossWasShown_) {
			bossRatio_ = target; // 出現した瞬間は、そのままの長さから始める
		}
		bossRatio_ += (target - bossRatio_) * 0.15f; // なめらかに減らす
		bossFill_->SetSize({kBossBarWidth * bossRatio_, kBossBarHeight});
	}
	bossWasShown_ = showBoss_;
}

void Hud::Draw() {
	Sprite::PreDraw();

	// プレイヤーのHP
	//   ・ダメージを受けた直後は、ハート全体が左右に揺れる
	//   ・失ったばかりのハートは、赤くふくらんでから消える
	//   ・HPが残り1のときは、最後のハートが鼓動する
	const int heartCount = (std::min)(playerMaxHp_, kMaxHearts);
	const float shakeRatio = heartShakeTimer_ / kHeartShakeTime;
	for (int i = 0; i < heartCount; ++i) {
		const size_t index = static_cast<size_t>(i);
		Vector2 position = {kHeartX + kHeartStep * static_cast<float>(i), kHeartY};
		float scale = 1.0f;

		if (shakeRatio > 0.0f) {
			position.x += std::sin(heartShakeTimer_ * 70.0f) * 6.0f * shakeRatio;
			position.y += std::cos(heartShakeTimer_ * 90.0f) * 3.0f * shakeRatio;
		}
		const bool isLow = playerHp_ == 1 && i == 0;
		if (isLow) {
			scale = 1.0f + 0.12f * std::abs(std::sin(heartTime_ * 6.0f));
		}

		const Vector2 size = {kHeartSize * scale, kHeartSize * scale};
		Sprite* sprite = i < playerHp_ ? heartsFull_[index] : heartsEmpty_[index];
		sprite->SetPosition(position);
		sprite->SetSize(size);
		sprite->Draw();

		// 失ったばかりのハート: 空のハートの上に、赤い大きめのハートが重なって消えていく
		if (i == lostHeartIndex_ && shakeRatio > 0.0f && i >= playerHp_) {
			Sprite* ghost = heartsFull_[index];
			const float grow = 1.0f + 0.9f * (1.0f - shakeRatio);
			ghost->SetPosition(position);
			ghost->SetSize({kHeartSize * grow, kHeartSize * grow});
			ghost->SetColor({1.0f, 0.3f, 0.3f, shakeRatio});
			ghost->Draw();
			ghost->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		}
	}

	// タイムとスコア
	labelTime_->Draw();
	timeDisplay_.Draw();
	labelScore_->Draw();
	scoreDisplay_.Draw();

	// ボスのHP
	if (showBoss_) {
		bossLabel_->Draw();
		bossBack_->Draw();
		bossFill_->Draw();
		bossFrame_->Draw();
	}

	Sprite::PostDraw();
}

// =========================================================
// リザルト
// =========================================================
void Hud::StartResult(float playTime, int wave, int score, int bestScore, bool newRecord) {
	resultTime_.SetText(FormatTime(playTime));
	resultWave_.SetText(std::to_string(wave));
	resultScore_.SetText(std::to_string(score));
	resultBest_.SetText(std::to_string(bestScore));
	isNewRecord_ = newRecord;
	resultTimer_ = 0.0f;
}

void Hud::UpdateResult() {
	resultTimer_ += 1.0f / 60.0f;

	// 暗くなりながら表示する
	const float t = std::clamp(resultTimer_ / 0.4f, 0.0f, 1.0f);
	resultOverlay_->SetColor({0.0f, 0.0f, 0.0f, 0.65f * t});

	// 「NEW RECORD!」と案内は点滅させる
	const float blink = 0.65f + 0.35f * std::sin(resultTimer_ * 5.0f);
	resultNewRecord_->SetColor({1.0f, 1.0f, 1.0f, blink});
	resultHint_->SetColor({1.0f, 1.0f, 1.0f, blink});
}

void Hud::DrawResult() {
	Sprite::PreDraw();

	resultOverlay_->Draw();
	resultTitle_->Draw();

	for (Sprite* label : resultLabels_) {
		label->Draw();
	}
	resultTime_.Draw();
	resultWave_.Draw();
	resultScore_.Draw();
	resultBest_.Draw();

	if (isNewRecord_) {
		resultNewRecord_->Draw();
	}
	if (IsResultReady()) {
		resultHint_->Draw();
	}

	Sprite::PostDraw();
}
