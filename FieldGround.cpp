#include "FieldGround.h"
#include "MyMatrix4x4.h"
#include <cassert>
#include <cmath>

using namespace KamataEngine;

FieldGround::~FieldGround() {}

void FieldGround::Initialize(Model* model, Camera* camera, float y) {
	assert(model);
	model_ = model;
	camera_ = camera;
	y_ = y;

	worldTransform_.Initialize();
	worldTransform_.translation_ = {0.0f, y_, 0.0f};
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void FieldGround::Update(const Vector3& followPosition) {
	// タイルの大きさの倍数の位置にそろえる
	const float x = std::floor(followPosition.x / kTileSize) * kTileSize;
	const float z = std::floor(followPosition.z / kTileSize) * kTileSize;
	worldTransform_.translation_ = {x, y_, z};
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void FieldGround::Draw() {
	Model::PreDraw();
	DrawInBatch();
	Model::PostDraw();
}

void FieldGround::DrawInBatch() { model_->Draw(worldTransform_, *camera_); }
