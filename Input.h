#pragma once
#include <windows.h>

namespace Input
{
    bool Initialize(HWND hWnd);
    void Update();
    void Release();
    bool IsKey(int keyCode);
	bool IsKeyDown(int keyCode);
	bool IsKeyUp(int keyCode);
};

