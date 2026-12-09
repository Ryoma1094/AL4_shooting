#pragma once
#include "KamataEngine.h"
#include <array>
#include <string>
#include <vector>

// 「0〜9」と「:」の画像を並べて、数字や時間を表示するクラス
class NumberDisplay {
public:
	enum class Align {
		kLeft,   // position が文字列の左端
		kCenter, // position が文字列の中心
		kRight,  // position が文字列の右端
	};

	NumberDisplay() = default;
	~NumberDisplay();
	NumberDisplay(const NumberDisplay&) = delete;
	NumberDisplay& operator=(const NumberDisplay&) = delete;

	// glyphTextures: '0'〜'9' の10枚と ':' の1枚(合計11枚)
	// slotCount: 表示できる最大の文字数 / position: 表示位置(縦は中心) / glyphWidth, glyphHeight: 1文字の大きさ
	void Initialize(const std::array<uint32_t, 11>& glyphTextures, int slotCount, const KamataEngine::Vector2& position, float glyphWidth, float glyphHeight, Align align);

	// 表示する文字列を変える('0'〜'9' と ':' が使える)。同じ文字列なら何もしない
	void SetText(const std::string& text);

	// Sprite::PreDraw と Sprite::PostDraw の間で呼ぶ
	void Draw();

private:
	static int GlyphIndex(char ch);
	float Advance(int glyph) const;

private:
	std::array<uint32_t, 11> textures_{};
	// 桁ごとに、実際に使った文字の分だけスプライトを作る(使うまでは nullptr)
	std::vector<std::array<KamataEngine::Sprite*, 11>> sprites_;
	std::vector<int> active_; // 各桁で表示中の文字(-1なら表示しない)
	KamataEngine::Vector2 position_{};
	float glyphWidth_ = 0.0f;
	float glyphHeight_ = 0.0f;
	Align align_ = Align::kLeft;
	std::string text_;
};
