#include "GameScene.h"
#include "KamataEngine.h"
#include "TitleScene.h"
#include <Windows.h>

using namespace KamataEngine;

// シーン管理用の列挙型
enum class Scene {
	kUnknown = 0,
	kTitle,
	kGame,
};

// グローバル変数
Scene scene = Scene::kTitle; // 最初のシーン
GameScene* gameScene = nullptr;
TitleScene* titleScene = nullptr;

// 関数プロトタイプ宣言
void UpdateScene();
void DrawScene();
void ChangeScene();

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// エンジンの初期化
	Initialize(L"LE2C_09_カワムラ_リョウマ_オレ・バナナ");

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// 最初のシーンの生成と初期化
	titleScene = new TitleScene();
	titleScene->Initialize();

	// メインループ
	while (true) {
		if (Update()) {
			break;
		}

		// --- 更新処理 ---
		ChangeScene(); // シーン切り替え判定
		UpdateScene(); // 現在シーンの更新

		// --- 描画処理 ---
		dxCommon->PreDraw();
		DrawScene(); // 現在シーンの描画
		dxCommon->PostDraw();
	}

	// 終了時にシーンを解放
	delete gameScene;
	delete titleScene;

	// エンジンの終了処理
	Finalize();

	return 0;
}

// --- シーン更新処理 ---
void UpdateScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Update(); //
		break;
	case Scene::kGame:
		gameScene->Update(); //
		break;
	}
}

// --- シーン描画処理 ---
void DrawScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Draw(); //
		break;
	case Scene::kGame:
		gameScene->Draw(); //
		break;
	}
}

// --- シーン切り替え処理 ---
void ChangeScene() {
	switch (scene) {
	case Scene::kTitle:
		if (titleScene->IsFinished()) {
			// シーン変更
			scene = Scene::kGame;
			// 旧シーン（タイトル）の解放
			delete titleScene;
			titleScene = nullptr;
			// 新シーン（ゲーム）の生成と初期化
			gameScene = new GameScene();
			gameScene->Initialize();
		}
		break;
	case Scene::kGame:
		if (gameScene->IsFinished()) {
			// シーン変更
			scene = Scene::kTitle;
			// 旧シーン（ゲーム）の解放
			delete gameScene;
			gameScene = nullptr;
			// 新シーン（タイトル）の生成と初期化
			titleScene = new TitleScene();
			titleScene->Initialize();
		}
		break;
	}
}