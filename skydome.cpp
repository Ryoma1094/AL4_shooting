#include "skydome.h"
#include <cassert>

using namespace KamataEngine;

void Skydome::Initialize(Model* model, Camera* camera) {
	// NULLポインタチェック
	assert(model);

	// 引数をメンバ変数に記録
	model_ = model;
	worldTransform_.Initialize();
	camera_ = camera;
}

void Skydome::Update() { 
	
	worldTransform_.TransferMatrix();
}

void Skydome::Draw() {

	Model::PreDraw();

	model_->Draw(worldTransform_, *camera_);

	Model::PostDraw();
}