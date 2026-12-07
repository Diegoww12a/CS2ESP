#include <windows.h>
#include <thread>
#include <chrono>
#include "memory/memory.h"
#include "math/math.h"
#include "overlay/overlay.h"
#include "esp/esp.h"

#define OFFSET_LOCALPLAYERPAWN 0x23C6268
#define OFFSET_VIEWMATRIX      0x23CB830
#define OFFSET_ENTITYLIST      0x2571220

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    if (!Overlay::Create(hInstance)) {
        MessageBoxW(NULL, L"Falha ao criar overlay", L"Erro", MB_OK);
        return 1;
    }

    if (!Memory::Attach(L"cs2.exe")) {
        MessageBoxW(NULL, L"CS2 n?o encontrado", L"Erro", MB_OK);
        return 1;
    }

    uintptr_t clientBase = Memory::GetModuleBase(L"client.dll");
    if (!clientBase) {
        MessageBoxW(NULL, L"client.dll n?o encontrada", L"Erro", MB_OK);
        return 1;
    }

    uintptr_t localPawnAddr = clientBase + OFFSET_LOCALPLAYERPAWN;
    uintptr_t viewMatrixAddr = clientBase + OFFSET_VIEWMATRIX;
    uintptr_t entityListAddr = clientBase + OFFSET_ENTITYLIST;

    ESP::Init(viewMatrixAddr, localPawnAddr, entityListAddr, clientBase);

    MSG msg = {0};
    while (true) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) break;
        }
        Overlay::Redraw();
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    Overlay::Destroy();
    return 0;
}
