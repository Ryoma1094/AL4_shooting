#include "Fade.h"
#include <algorithm>

using namespace KamataEngine;

void Fade::Initialize() {
	// スプライト生成（テクスチャなし(0)、初期位置(0,0)）
	sprite_ = Sprite::Create(0, {0.0f, 0.0f});

	// 画面全画面サイズに設定 (1280x720)
	sprite_->SetSize(Vector2(1280.0f, 720.0f));

	// 色を黒(RGBA: 0, 0, 0, 1)に設定
	sprite_->SetColor(Vector4(0.0f, 0.0f, 0.0f, 1.0f));
}

void Fade::Start(Status status, float duration) {
	status_ = status;
	duration_ = duration;
	counter_ = 0.0f;
}

void Fade::Stop() { status_ = Status::None; }

bool Fade::IsFinished() const {
	switch (status_) {
	case Status::FadeIn:
	case Status::FadeOut:
		return counter_ >= duration_;
	default:
		return true;
	}
}

void Fade::Update() {
	// フェード状態による分岐
	switch (status_) {
	case Status::None:
		// 何もしない
		break;

	case Status::FadeIn:
		// 1フレーム分の秒数をカウントアップ（std::minで打ち止め）
		counter_ += 1.0f / 60.0f;
		counter_ = (std::min)(counter_, duration_);

		// フェードイン：黒(1.0f)から透明(0.0f)へ
		if (duration_ > 0.0f) {
			float alpha = 1.0f - (counter_ / duration_);
			sprite_->SetColor(Vector4(0.0f, 0.0f, 0.0f, std::clamp(alpha, 0.0f, 1.0f)));
		}
		break;

	case Status::FadeOut:
		// 1フレーム分の秒数をカウントアップ（std::minで打ち止め）
		counter_ += 1.0f / 60.0f;
		counter_ = (std::min)(counter_, duration_);

		// フェードアウト：透明(0.0f)から黒(1.0f)へ
		if (duration_ > 0.0f) {
			float alpha = counter_ / duration_;
			sprite_->SetColor(Vector4(0.0f, 0.0f, 0.0f, std::clamp(alpha, 0.0f, 1.0f)));
		}
		break;
	}
}

void Fade::Draw() {
	// フェード状態でない場合は描画をスキップ（描画コスト削減）
	if (status_ == Status::None) {
		return;
	}

	// スプライト描画の前処理
	Sprite::PreDraw();

	// スプライトの描画
	if (sprite_) {
		sprite_->Draw();
	}

	// スプライト描画の後処理
	Sprite::PostDraw();
}