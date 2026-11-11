#include "WorldTransform.h"
#include "MyMatrix4x4.h"

using namespace KamataEngine;

void WorldTransformUpdate(WorldTransform& worldTransform) {

	//========================
	// 行列生成
	//========================

	Matrix4x4 scaleMatrix = MakeScaleMatrix(worldTransform.scale_);

	Matrix4x4 rotateMatrix = MakeRotateMatrix(worldTransform.rotation_);

	Matrix4x4 translateMatrix = MakeTranslateMatrix(worldTransform.translation_);

	//========================
	// ワールド行列合成
	//========================

	worldTransform.matWorld_ = Multiply(Multiply(scaleMatrix, rotateMatrix), translateMatrix);

	//========================
	// GPU転送
	//========================
	worldTransform.TransferMatrix();

}