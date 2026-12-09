#pragma once
#include "KamataEngine.h"

// 地面(同じ模様のタイルを敷き詰めた大きな板)。
// プレイヤーを追いかけて動くが、タイルの大きさの単位でしか動かないので、
// 模様は地面に張りついたまま見える(プレイヤーが動くと、地面が流れていく)
class FieldGround {
public:
	~FieldGround();

	// model: "ground"、y: 地面の高さ
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, float y);

	// followPosition の近くに地面を置く(タイル1枚ぶんの単位でそろえる)
	void Update(const KamataEngine::Vector3& followPosition);

	// 単独で描く(PreDraw/PostDrawも行う)
	void Draw();
	// すでに Model::PreDraw したあとに、他のモデルといっしょに描く
	void DrawInBatch();

	// ゲーム中のキャラクターの足元の高さ(プレイヤーは中心が原点のモデルなので、少し下にする)
	static constexpr float kPlayGroundY = -1.0f;
	// タイル1枚の大きさ(models/ground のモデルと合わせる)
	static constexpr float kTileSize = 4.0f;

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	float y_ = 0.0f;
};
