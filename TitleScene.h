#pragma once
#include "Fade.h"
#include "KamataEngine.h"

class TitleScene {
public:
	// シーンのフェーズ
	enum class Phase {
		kFadeIn,  // フェードイン
		kMain,    // メイン部
		kFadeOut, // フェードアウト
	};

	~TitleScene();

	// 初期化
	void Initialize();
	// 更新
	void Update();
	// 描画
	void Draw();

	// 終了フラグ
	bool finished_ = false;
	// シーン終了フラグの取得
	bool IsFinished() const { return finished_; }

private:
	// 現在のフェーズ
	Phase phase_ = Phase::kFadeIn;

	// タイトルモデル
	KamataEngine::Model* modelTitle_ = nullptr;
	// タイトルの行列変換データ
	KamataEngine::WorldTransform titleTransform_;
	// カメラ
	KamataEngine::Camera camera_;

	// フェード
	Fade* fade_ = nullptr;
};