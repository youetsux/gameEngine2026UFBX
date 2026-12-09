#include "Input.h"
#include <GameInput.h>
#include <array>
#include <vector>
#pragma comment(lib, "gameinput.lib")


namespace {
	HWND window = nullptr;
	IGameInput* api = nullptr;
	//IGameInputDevice* keyboard = nullptr;
	using namespace DirectX;
}

namespace Input::Key
{
	std::vector<GameInputKeyState> heldKeys;
	std::array<bool, 256> currentKeys = {};
	std::array<bool, 256> previousKeys = {};

	static void Read(bool active)
	{
		previousKeys = currentKeys;
		currentKeys.fill(false);

		IGameInputReading* reading = nullptr;
		HRESULT hr = api->GetCurrentReading(GameInputKindKeyboard, nullptr, &reading);
		if (FAILED(hr)) return;

		heldKeys.resize(reading->GetKeyCount());
		if (heldKeys.empty() == false){
			int count = reading->GetKeyState((int)heldKeys.size(), heldKeys.data());
			for (int i = 0; i < count; ++i)
				currentKeys[heldKeys[i].virtualKey] = true;
		}
		reading->Release();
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

	static void Reset()
	{
		currentKeys.fill(false);
		previousKeys.fill(false);
		heldKeys.clear();
	}
}







namespace Input::Mouse
{
	static unsigned int currentButtons = 0; // 現在のボタン状態をビットで保持する変数
	static unsigned int previousButtons = 0;// 前回のボタン状態をビットで保持する変数
	static XMFLOAT3 mouseMove = {};// マウスの移動量を保持する変数
	static XMFLOAT3 mousePos_ = {};// マウスの位置を保持する変数
	static GameInputMouseState lastMouse = {};// マウスの状態を保持する変数
	static bool haveMouse = false;// マウスが存在するかどうかを示すフラグ

	static void Read(bool active)
	{
		previousButtons = currentButtons;// 前回のボタン状態を保存
		currentButtons = 0;// 現在のボタン状態を初期化
		mouseMove = {};// マウスの移動量を初期化

		if (!active) {
			haveMouse = false;
			return;
		}
		
		POINT point = {};
		if (GetCursorPos(&point) && ScreenToClient(window, &point))
		{
			mousePos_ = XMFLOAT3((float)point.x, (float)point.y, 0.0f);// マウスの位置を更新
		}

		
		IGameInputReading* reading = nullptr;
		GameInputMouseState state = {};
		HRESULT hr = api->GetCurrentReading(GameInputKindMouse, nullptr, &reading);
		if (FAILED(hr)) return;
		if (reading->GetMouseState(&state) == false) {
			haveMouse = false;
			return;
		}
		reading->Release();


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

	bool IsPressed(GameInputMouseButtons button)
	{
		if ((currentButtons & button) != 0)
		{
			return true;
		}
		else
		{
			return false;
		}
		
	}

	bool IsDown(GameInputMouseButtons button)
	{
		bool now = (currentButtons & button) != 0;
		bool prev = (previousButtons & button) != 0;
		return now && !prev;
	}

	bool IsUp(GameInputMouseButtons button)
	{
		bool now = (currentButtons & button) != 0;
		bool prev = (previousButtons & button) != 0;
		return !now && prev;
	}

	DirectX::XMFLOAT3 GetPosition()
	{
		return mousePos_;
	}

	DirectX::XMFLOAT3 GetMove()
	{
		return mouseMove;
	}

	static void Reset()
	{
		currentButtons = 0;
		previousButtons = 0;
		mouseMove = {};
		mousePos_ = {};
		lastMouse = {};
		haveMouse = false;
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
	bool active = false;
	if (!api || GetForegroundWindow() != window) {
		return;
	}
	else
	{
		active = true;
	}
	Key::Read(active);
	Mouse::Read(active);
	//Pad::Read(active);
}

void Input::Release()
{
	Key::Reset();
	Mouse::Reset();

	if (api) {
		api->Release();
		api = nullptr;
	}
	window = nullptr;
}