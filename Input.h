#pragma once
#include <windows.h>
#include <DirectXMath.h>
#include <GameInput.h>

namespace Input
{
    bool Initialize(HWND hWnd);
    void Update();
    void Release();

    namespace Key
    {
        // IsPressed：押している間、IsDown：押した瞬間、IsUp：離した瞬間
        bool IsPressed(int keyCode);
        bool IsDown(int keyCode);
        bool IsUp(int keyCode);
    }

    namespace Mouse
    {
        // IsPressed：押している間、IsDown：押した瞬間、IsUp：離した瞬間
        bool IsPressed(GameInputMouseButtons button);
        bool IsDown(GameInputMouseButtons button);
        bool IsUp(GameInputMouseButtons button);
        DirectX::XMFLOAT3 GetPosition();
        //void SetPosition(int x, int y);
        DirectX::XMFLOAT3 GetMove();
        constexpr auto LEFT = GameInputMouseLeftButton;
        constexpr auto RIGHT = GameInputMouseRightButton;
        constexpr auto MIDDLE = GameInputMouseMiddleButton;
        constexpr auto X1 = GameInputMouseButton4;
        constexpr auto X2 = GameInputMouseButton5;
    }

    namespace Pad
    {
        constexpr int MAX_COUNT = 4;
        constexpr auto A = GameInputGamepadA;
        constexpr auto B = GameInputGamepadB;
        constexpr auto X = GameInputGamepadX;
        constexpr auto Y = GameInputGamepadY;
        constexpr auto LB = GameInputGamepadLeftShoulder;
        constexpr auto RB = GameInputGamepadRightShoulder;
        constexpr auto UP = GameInputGamepadDPadUp;
        constexpr auto DOWN = GameInputGamepadDPadDown;
        constexpr auto LEFT = GameInputGamepadDPadLeft;
        constexpr auto RIGHT = GameInputGamepadDPadRight;
        constexpr auto MENU = GameInputGamepadMenu;
        constexpr auto VIEW = GameInputGamepadView;
        constexpr auto LS = GameInputGamepadLeftThumbstick;
        constexpr auto RS = GameInputGamepadRightThumbstick;
        int GetCount();
        bool IsConnected(int id = 0);
        bool IsPressed(GameInputGamepadButtons button, int id = 0);
        bool IsDown(GameInputGamepadButtons button, int id = 0);
        bool IsUp(GameInputGamepadButtons button, int id = 0);
        DirectX::XMFLOAT3 GetStickL(int id = 0);
        float GetTriggerL(int id = 0);
        DirectX::XMFLOAT3 GetStickR(int id = 0);
        float GetTriggerR(int id = 0);
    }

}
