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
	previousKeys = currentKeys;
	currentKeys.fill(false);
	if (!api || GetForegroundWindow() != window) {
		return;
	}
	ReadKeys();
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

bool Input::IsKey(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return currentKeys[keyCode];
}

bool Input::IsKeyDown(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return currentKeys[keyCode] && !previousKeys[keyCode];
}

bool Input::IsKeyUp(int keyCode)
{
	if (keyCode < 0 || keyCode >= 256) return false;
	return !currentKeys[keyCode] && previousKeys[keyCode];
}
