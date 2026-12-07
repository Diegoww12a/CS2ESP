#pragma once
#include <windows.h>
#include "../math/math.h"

class ESP {
public:
    static void Init(uintptr_t viewMatrixAddr, uintptr_t localPawnAddr, uintptr_t entityListAddr, uintptr_t clientBase);
    static void Render();

private:
    static uintptr_t viewMatrixAddr;
    static uintptr_t localPawnAddr;
    static uintptr_t entityListAddr;
    static uintptr_t clientBase;

    static void DrawBox(int x, int y, int w, int h, COLORREF color);
    static void DrawText(int x, int y, const wchar_t* text, COLORREF color);
    static void DrawHealthBar(int x, int y, int health, int maxHealth);
};
