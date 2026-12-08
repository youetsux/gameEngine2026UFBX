#include "Input.h"
#include <GameInput.h>
#include <array>
#include <vector>
#pragma comment(lib, "gameinput.lib")


namespace {
	HWND window = nullptr;
	IGameInput* api = nullptr;
	IGameInputDevice* keyboard = nullptr;
	std::vector<GameInputKeyState> heldKeys;
	std::array<bool, 256> currentKeys = {};
	std::array<bool, 256> previousKeys = {};
	using namespace DirectX;
}

namespace Input::Key
{
	void ReadKeys()
	{
		IGameInputReading* reading = nullptr;
		HRESULT hr = api->GetCurrentReading(GameInputKindKeyboard, nullptr, &reading);
		if (FAILED(hr)) return;
		heldKeys.resize(reading->GetKeyCount());
		if (heldKeys.empty()) return;
		int count = reading->GetKeyState((int)heldKeys.size(), heldKeys.data());
		for (int i = 0; i < count; ++i)
			currentKeys[heldKeys[i].virtualKey] = true;
	}
}


bool Input::Initialize(HWND hWnd)
{
	Input::Release();
	window = hWnd;
	HRESULT hr = GameInputCreate(&api);

	if (FAILED(hr)) {
		Input::Release();
		return false;
	}
	return true;
}

void Input::Update()
{
	//キーボードの設定

	previousKeys = currentKeys;
	currentKeys.fill(false);
	if (!api || GetForegroundWindow() != window) {
		return;
	}
	Key::ReadKeys();
}

void Input::Release()
{
	if (keyboard) {
		keyboard->Release();
		keyboard = nullptr;
	}
	if (api) {
		api->Release();
		api = nullptr;
	}
	window = nullptr;
	currentKeys.fill(false);
}

bool Input::Key::IsPressed(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return currentKeys[keyCode];
}

bool Input::Key::IsDown(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return currentKeys[keyCode] && !previousKeys[keyCode];
}

bool Input::Key::IsUp(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return !currentKeys[keyCode] && previousKeys[keyCode];
}


namespace Input::Mouse
{
	static unsigned int currentButtons = 0; // 現在のボタン状態をビットで保持する変数
	static unsigned int previousButtons = 0;// 前回のボタン状態をビットで保持する変数
	static XMFLOAT3 mouseMove = {};// マウスの移動量を保持する変数
	static POINT mousePos_;// マウスの位置を保持する変数
	static GameInputMouseState lastMouse;// マウスの状態を保持する変数
	static bool haveMouse;// マウスが存在するかどうかを示すフラグ

	static void Read(bool active)
	{
		previousButtons = currentButtons;// 前回のボタン状態を保存
		currentButtons = 0;// 現在のボタン状態を初期化
		mouseMove = {};// マウスの移動量を初期化

		if (!active) {
			haveMouse = false;
			return;
		}
		
		
		IGameInputReading* reading = nullptr;
		GameInputMouseState state = {};
		HRESULT hr = api->GetCurrentReading(GameInputKindMouse, 
			                                nullptr, &reading);
		if (FAILED(hr)) return;
		if (reading->GetMouseState(&state) == false) {
			haveMouse = false;
			return;
		}
		currentButtons = (UINT)state.buttons;// 現在のボタン状態を更新
		if (haveMouse == true)
		{
			mouseMove.x = (float)(state.positionX - lastMouse.positionX);// マウスの移動量を計算
			mouseMove.y = (float)(state.positionY - lastMouse.positionY);// マウスの移動量を計算
			mouseMove.z = (float)(state.wheelY - lastMouse.wheelY);// マウスの移動量を計算
		}
		lastMouse = state;
		haveMouse = true;
	}
}
