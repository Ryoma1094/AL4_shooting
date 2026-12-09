#include "NumberDisplay.h"

using namespace KamataEngine;

NumberDisplay::~NumberDisplay() {
	for (auto& slot : sprites_) {
		for (Sprite* sprite : slot) {
			delete sprite;
		}
	}
}

void NumberDisplay::Initialize(const std::array<uint32_t, 11>& glyphTextures, int slotCount, const Vector2& position, float glyphWidth, float glyphHeight, Align align) {
	textures_ = glyphTextures;
	position_ = position;
	glyphWidth_ = glyphWidth;
	glyphHeight_ = glyphHeight;
	align_ = align;
	text_.clear();

	sprites_.clear();
	sprites_.resize(static_cast<size_t>(slotCount)); // すべて nullptr で始まる
	active_.assign(static_cast<size_t>(slotCount), -1);
}

int NumberDisplay::GlyphIndex(char ch) {
	if (ch >= '0' && ch <= '9') {
		return ch - '0';
	}
	if (ch == ':') {
		return 10;
	}
	return -1;
}

// 文字の送り幅(「:」は狭くする)
float NumberDisplay::Advance(int glyph) const { return (glyph == 10) ? glyphWidth_ * 0.6f : glyphWidth_ * 0.9f; }

void NumberDisplay::SetText(const std::string& text) {
	if (text == text_) {
		return;
	}
	text_ = text;

	// 桁が足りないときは、右側(下の桁)を残す
	const size_t slotCount = sprites_.size();
	const std::string shown = (text.size() > slotCount) ? text.substr(text.size() - slotCount) : text;

	// 全体の幅から、並べ始める位置を決める
	float total = 0.0f;
	for (char ch : shown) {
		total += Advance(GlyphIndex(ch) < 0 ? 0 : GlyphIndex(ch));
	}
	float x = position_.x;
	if (align_ == Align::kCenter) {
		x -= total * 0.5f;
	} else if (align_ == Align::kRight) {
		x -= total;
	}

	for (size_t i = 0; i < slotCount; ++i) {
		active_[i] = -1;
		if (i >= shown.size()) {
			continue;
		}

		const int glyph = GlyphIndex(shown[i]);
		const float advance = Advance(glyph < 0 ? 0 : glyph);
		if (glyph >= 0) {
			Sprite*& sprite = sprites_[i][static_cast<size_t>(glyph)];
			if (!sprite) {
				sprite = Sprite::Create(textures_[static_cast<size_t>(glyph)], {0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, {0.5f, 0.5f});
				sprite->SetSize({glyphWidth_, glyphHeight_});
			}
			sprite->SetPosition({x + advance * 0.5f, position_.y});
			active_[i] = glyph;
		}
		x += advance;
	}
}

void NumberDisplay::Draw() {
	for (size_t i = 0; i < sprites_.size(); ++i) {
		if (active_[i] >= 0) {
			sprites_[i][static_cast<size_t>(active_[i])]->Draw();
		}
	}
}
