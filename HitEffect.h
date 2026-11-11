#pragma once
#include "KamataEngine.h"
#include <array>

/// <summary>
/// ヒット演出用エフェクト
/// </summary>
class HitEffect {
public:
	// 状態の定義（スプレッド・フェード・デス）
	enum class State {
		kSpread, // ① 拡大アニメーション（スプレッド）
		kFade,   // ② フェードアウトで消える
		kDeath   // ③ デス状態（インスタンスごと消滅）
	};

	// インスタンス生成と初期化
	static HitEffect* Create(const KamataEngine::Vector3& position);

	// セッター（静的メンバ関数）
	static void SetModel(KamataEngine::Model* model) { model_ = model; }
	static void SetCamera(KamataEngine::Camera* camera) { camera_ = camera; }

	// 初期化
	void Initialize(const KamataEngine::Vector3& position);
	// 更新
	void Update();
	// 描画
	void Draw();

	// デスフラグの取得（資料通りの実装）
	bool IsDead() const { return state_ == State::kDeath; }

private:
	// モデル（借りてくる用）
	static KamataEngine::Model* model_;
	// カメラ（借りてくる用）
	static KamataEngine::Camera* camera_;

	// 円のワールドトランスフォーム
	KamataEngine::WorldTransform circleWorldTransform_;

	// 楕円の個数定数
	static inline const size_t kNumEllipses = 3;

	// 楕円のワールドトランスフォーム
	std::array<KamataEngine::WorldTransform, kNumEllipses> ellipseWorldTransforms_;

	// 楕円のサイズ定数（幅と長さ）
	static inline const float kEllipseWidth = 0.2f;
	static inline const float kEllipseLength = 3.0f;

	// 状態変数
	State state_ = State::kSpread;

	// カウンタ
	uint32_t counter_ = 0;

	// 各状態の所要フレーム数
	static inline const uint32_t kSpreadDuration = 10; // スプレッドにかけるフレーム数
	static inline const uint32_t kFadeDuration = 10;   // フェードにかけるフレーム数

	// カラー（アルファ値変化用）
	KamataEngine::Vector4 color_ = {1.0f, 1.0f, 1.0f, 1.0f};
};