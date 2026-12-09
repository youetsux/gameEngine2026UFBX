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


}
