#pragma once
#include <windows.h>
#include <DirectXMath.h>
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
        bool IsPressed(int buttonCode);
        bool IsDown(int buttonCode);
        bool IsUp(int buttonCode);
        DirectX::XMFLOAT3 GetPosition();
        void SetPosition(int x, int y);
        DirectX::XMFLOAT3 GetMove();
    }
}
