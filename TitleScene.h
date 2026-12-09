#pragma once
#include "Fade.h"
#include "FieldGround.h"
#include "KamataEngine.h"
#include <array>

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
	// 行列を作ってGPUへ転送
	void UpdateMatrix(KamataEngine::WorldTransform& worldTransform);

private:
	// 現在のフェーズ
	Phase phase_ = Phase::kFadeIn;

	// タイトル画面の経過時間(秒)
	float timer_ = 0.0f;

	// モデル
	KamataEngine::Model* modelTitle_ = nullptr;      // 「オレ・バナナ」ロゴ
	KamataEngine::Model* modelPressSpace_ = nullptr; // 「PRESS SPACE」(任意)
	KamataEngine::Model* modelPlayer_ = nullptr;
	KamataEngine::Model* modelEnemy_ = nullptr;
	KamataEngine::Model* modelSky_ = nullptr;    // 空(内向きの大きな球)
	KamataEngine::Model* modelGround_ = nullptr; // 地面
	KamataEngine::Model* modelTree_ = nullptr;   // バナナの木
	KamataEngine::Model* modelHill_ = nullptr;   // 遠くの丘
	KamataEngine::Model* modelCloud_ = nullptr;  // 雲

	// 行列変換データ
	KamataEngine::WorldTransform titleTransform_;
	KamataEngine::WorldTransform pressSpaceTransform_;
	KamataEngine::WorldTransform playerTransform_;

	// 行進する敵
	static constexpr int kEnemyCount = 4;
	std::array<KamataEngine::WorldTransform, kEnemyCount> enemyTransforms_;

	// ロゴのふちどり(明るい背景でも読めるように、黒っぽいロゴを少しずらして後ろに重ねる)
	static constexpr int kOutlineCount = 4;
	std::array<KamataEngine::WorldTransform, kOutlineCount> outlineTransforms_;
	KamataEngine::ObjectColor outlineColor_;

	// 背景
	KamataEngine::WorldTransform skyTransform_;
	FieldGround ground_;
	static constexpr int kTreeCount = 8;
	static constexpr int kHillCount = 3;
	static constexpr int kCloudCount = 4;
	std::array<KamataEngine::WorldTransform, kTreeCount> treeTransforms_;
	std::array<KamataEngine::WorldTransform, kHillCount> hillTransforms_;
	std::array<KamataEngine::WorldTransform, kCloudCount> cloudTransforms_;

	// カメラ
	KamataEngine::Camera camera_;

	// フェード
	Fade* fade_ = nullptr;
};
