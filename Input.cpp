#include "Input.h"
#include <GameInput.h>
#include <array>
#include <vector>
#include <mutex>

#pragma comment(lib, "gameinput.lib")


namespace {
	HWND window = nullptr;
	IGameInput* api = nullptr;
	//IGameInputDevice* keyboard = nullptr;
	const float DEAD_ZONE = 0.2f;// ゲームパッドのスティックのデッドゾーン（0.0～1.0）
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
		if (heldKeys.empty() == false) {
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




namespace Input::Pad
{
	static IGameInputDevice* devices[MAX_COUNT] = {};
	static GameInputGamepadState current[MAX_COUNT] = {};
	static GameInputGamepadState previous[MAX_COUNT] = {};
	static bool changed[MAX_COUNT] = {};
	static std::mutex deviceMutex;
	static GameInputCallbackToken token = {};
	static bool registered = false;

	static void CALLBACK DeviceChanged(GameInputCallbackToken, void*, IGameInputDevice* device,
		uint64_t, GameInputDeviceStatus status, GameInputDeviceStatus)
	{
		std::lock_guard<std::mutex> lock(deviceMutex);
		for (int i = 0; i < MAX_COUNT; ++i)
		{
			if (devices[i] != device) continue;
			if ((status & GameInputDeviceConnected) == 0)
			{
				devices[i]->Release();
				devices[i] = nullptr;
				changed[i] = true;
			}
			return;
		}
		if ((status & GameInputDeviceConnected) == 0) return;
		// 新しく接続された機器を空いている番号に登録する。
		for (int i = 0; i < MAX_COUNT; ++i)
		{
			if (devices[i] != nullptr) continue;
			device->AddRef();
			devices[i] = device;
			changed[i] = true;
			return;
		}
	}

	static bool Initialize()
	{
		HRESULT hr = api->RegisterDeviceCallback(nullptr, GameInputKindGamepad,
			GameInputDeviceConnected, GameInputBlockingEnumeration, nullptr, DeviceChanged, &token);
		registered = SUCCEEDED(hr);
		return registered;
	}

	static void Read(bool active)
	{
		std::lock_guard<std::mutex> lock(deviceMutex);
		for (int i = 0; i < MAX_COUNT; ++i)
		{
			previous[i] = current[i];
			current[i] = {};
			if (changed[i] || !active)
			{
				previous[i] = {};
				changed[i] = false;
			}
			if (!active || devices[i] == nullptr) continue;
			IGameInputReading* reading = nullptr;
			HRESULT hr = api->GetCurrentReading(GameInputKindGamepad, devices[i], &reading);
			if (FAILED(hr)) continue;
			reading->GetGamepadState(&current[i]);
			reading->Release();
		}
	}

	static void Reset()
	{
		if (registered)
		{
			api->UnregisterCallback(token, UINT64_MAX);
			registered = false;
		}
		for (int i = 0; i < MAX_COUNT; ++i)
		{
			if (devices[i] != nullptr)
			{
				devices[i]->Release();
				devices[i] = nullptr;
			}
			current[i] = {};
			previous[i] = {};
			changed[i] = false;
		}
	}

	int GetCount()
	{
		std::lock_guard<std::mutex> lock(deviceMutex);
		int count = 0;
		for (int i = 0; i < MAX_COUNT; ++i)
		{
			if (devices[i] != nullptr) ++count;
		}
		return count;
	}

	bool IsConnected(int id)
	{
		if (id < 0 || id >= MAX_COUNT) return false;
		std::lock_guard<std::mutex> lock(deviceMutex);
		return devices[id] != nullptr;
	}

	bool IsPressed(GameInputGamepadButtons button, int id)
	{
		if (id < 0 || id >= MAX_COUNT) return false;
		bool now = (current[id].buttons & button) != 0;
		return now;
	}

	bool IsDown(GameInputGamepadButtons button, int id)
	{
		if (id < 0 || id >= MAX_COUNT) return false;
		bool now = (current[id].buttons & button) != 0;
		bool before = (previous[id].buttons & button) != 0;
		return now && !before;
	}

	bool IsUp(GameInputGamepadButtons button, int id)
	{
		if (id < 0 || id >= MAX_COUNT) return false;
		bool now = (current[id].buttons & button) != 0;
		bool before = (previous[id].buttons & button) != 0;
		return !now && before;
	}

	XMFLOAT3 GetStickL(int id)
	{
		if (id < 0 || id >= MAX_COUNT) return {};
		float x = current[id].leftThumbstickX;
		float y = current[id].leftThumbstickY;

		//// 動作確認用。デッドゾーンを適用する前の値を表示する
		//wchar_t title[128];
		//swprintf_s(title, L"左スティック   X = %.3f   Y = %.3f", x, y);
		//SetWindowTextW(window, title);

		if (x * x + y * y < DEAD_ZONE * DEAD_ZONE)
			return { 0,0,0 };
		return XMFLOAT3(x, y, 0);
	}

	float GetTriggerL(int id)
	{
		if (id < 0 || id >= MAX_COUNT) return 0;
		return current[id].leftTrigger;
	}

	XMFLOAT3 GetStickR(int id)
	{
		if (id < 0 || id >= MAX_COUNT) return {};
		float x = current[id].rightThumbstickX;
		float y = current[id].rightThumbstickY;
		if (x * x + y * y < DEAD_ZONE * DEAD_ZONE) return { 0,0,0 };
		return XMFLOAT3(x, y, 0);
	}

	float GetTriggerR(int id)
	{
		if (id < 0 || id >= MAX_COUNT) return 0;
		return current[id].rightTrigger;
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
	//　12/10追加
	if (!Pad::Initialize())
	{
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
	Pad::Read(active); // 12/10追加
}

void Input::Release()
{
	Key::Reset();
	Mouse::Reset();
	Pad::Reset(); // 12/10追加

	if (api) {
		api->Release();
		api = nullptr;
	}
	window = nullptr;
}