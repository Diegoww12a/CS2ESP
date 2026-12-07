#include "esp.h"
#include "../memory/memory.h"
#include "../overlay/overlay.h"
#include <sstream>
#include <iomanip>

uintptr_t ESP::viewMatrixAddr = 0;
uintptr_t ESP::localPawnAddr = 0;
uintptr_t ESP::entityListAddr = 0;
uintptr_t ESP::clientBase = 0;

// Offsets de membros (baseados no JSON anterior ? AGUARDANDO CONFIRMA??O)
#define OFFSET_HEALTH           0x34C
#define OFFSET_TEAM             0x3E7
#define OFFSET_ORIGIN           0x13B8
#define OFFSET_PLAYER_NAME      0x6F4
#define OFFSET_HPLAYERPAWN      0x914
#define OFFSET_HIGHEST_ENTITY   0x2090   // dentro de dwGameEntitySystem

void ESP::Init(uintptr_t viewMatrix, uintptr_t localPawn, uintptr_t entityList, uintptr_t base) {
    viewMatrixAddr = viewMatrix;
    localPawnAddr = localPawn;
    entityListAddr = entityList;
    clientBase = base;
}

void ESP::Render() {
    if (!viewMatrixAddr || !localPawnAddr || !entityListAddr) return;

    HDC hdc = Overlay::GetMemDC();
    if (!hdc) return;

    int screenWidth = Overlay::GetWidth();
    int screenHeight = Overlay::GetHeight();

    // --- QUADRADO VERMELHO DE TESTE (overlay funcionando) ---
    RECT rect = { 10, 10, 210, 210 };
    HBRUSH redBrush = CreateSolidBrush(RGB(255, 0, 0));
    FillRect(hdc, &rect, redBrush);
    DeleteObject(redBrush);

    // --- DEPURA??O ---
    std::wstringstream debug;
    debug << L"clientBase: " << (void*)clientBase << L"\n";
    debug << L"localPawnAddr: " << (void*)localPawnAddr << L"\n";

    // L? o local pawn
    uintptr_t localPawn = Memory::Read<uintptr_t>(localPawnAddr);
    if (!localPawn) {
        debug << L"localPawn = 0 (ERRO!)\n";
        DrawText(10, 220, debug.str().c_str(), RGB(255, 255, 0));
        return;
    }
    debug << L"localPawn: " << (void*)localPawn << L"\n";

    int localTeam = Memory::Read<int>(localPawn + OFFSET_TEAM);
    debug << L"localTeam: " << localTeam << L"\n";

    // L? a view matrix (dereferencia o ponteiro)
    uintptr_t viewMatrixPtr = Memory::Read<uintptr_t>(viewMatrixAddr);
    Matrix4x4 viewMatrix = Memory::Read<Matrix4x4>(viewMatrixPtr);
    debug << L"viewMatrix[0][0]: " << std::fixed << std::setprecision(6) << viewMatrix.m[0][0] << L"\n";

    // L? o maior ?ndice de entidade
    int highestEntity = Memory::Read<int>(entityListAddr + OFFSET_HIGHEST_ENTITY);
    debug << L"highestEntity: " << highestEntity << L"\n";

    // Mostra as primeiras 5 entradas para debug
    for (int i = 1; i <= 5; i++) {
        uintptr_t entry = Memory::Read<uintptr_t>(entityListAddr + (i * 0x10));
        debug << L"ent[" << i << L"]: " << (void*)entry << L" ";
    }
    debug << L"\n";

    DrawText(10, 220, debug.str().c_str(), RGB(0, 255, 255));

    // --- ESP PRINCIPAL ---
    int enemyCount = 0;
    int validControllers = 0;
    int maxIndex = (highestEntity > 0 && highestEntity < 2048) ? highestEntity : 64;

    for (int i = 1; i <= maxIndex; i++) {
        // L? a entry da entity list
        uintptr_t entry = Memory::Read<uintptr_t>(entityListAddr + (i * 0x10));
        if (!entry) continue;

        // Interpreta como controller
        uintptr_t controller = entry;

        // L? o handle do pawn
        uintptr_t pawnHandle = Memory::Read<uintptr_t>(controller + OFFSET_HPLAYERPAWN);
        uintptr_t pawn = 0;

        if (pawnHandle && pawnHandle < 0x10000) {
            // Resolve handle: entityListAddr + (handle & 0x7FFF) * 0x10
            int index = pawnHandle & 0x7FFF;
            if (index > 0) {
                pawn = Memory::Read<uintptr_t>(entityListAddr + (index * 0x10));
            }
        }

        // Se n?o resolveu, tenta usar a entry diretamente como pawn
        if (!pawn) pawn = controller;

        if (!pawn || pawn == localPawn) continue;

        validControllers++;

        int health = Memory::Read<int>(pawn + OFFSET_HEALTH);
        int team = Memory::Read<int>(pawn + OFFSET_TEAM);
        Vector3 position = Memory::Read<Vector3>(pawn + OFFSET_ORIGIN);

        // Filtros
        if (health <= 0 || health > 100) continue;
        if (team == localTeam) continue;
        if (position.x == 0 && position.y == 0 && position.z == 0) continue;

        Vector3 screenPos;
        if (!Math::WorldToScreen(position, screenPos, viewMatrix, screenWidth, screenHeight)) continue;

        enemyCount++;

        // Tenta ler o nome do controller
        wchar_t name[64] = {0};
        Memory::ReadRaw(controller + OFFSET_PLAYER_NAME, name, 64);

        int boxHeight = 80;
        int boxWidth = 50;
        // Desenha quadrado verde
        DrawBox((int)screenPos.x - boxWidth/2, (int)screenPos.y - boxHeight, boxWidth, boxHeight, RGB(0, 255, 0));
        DrawText((int)screenPos.x, (int)screenPos.y - boxHeight - 20, name, RGB(255, 255, 255));
        DrawHealthBar((int)screenPos.x - boxWidth/2, (int)screenPos.y - boxHeight, health, 100);
    }

    std::wstringstream ss;
    ss << L"Controllers: " << validControllers << L"  Inimigos: " << enemyCount;
    DrawText(10, 310, ss.str().c_str(), RGB(0, 255, 0));
}

void ESP::DrawBox(int x, int y, int w, int h, COLORREF color) {
    HDC hdc = Overlay::GetMemDC();
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    SelectObject(hdc, pen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x, y, x + w, y + h);
    DeleteObject(pen);
}

void ESP::DrawText(int x, int y, const wchar_t* text, COLORREF color) {
    HDC hdc = Overlay::GetMemDC();
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    TextOutW(hdc, x, y, text, (int)wcslen(text));
}

void ESP::DrawHealthBar(int x, int y, int health, int maxHealth) {
    HDC hdc = Overlay::GetMemDC();
    int barWidth = 4;
    int barHeight = 80;
    int fill = (health * barHeight) / maxHealth;

    RECT rect = { x - 8, y, x - 8 + barWidth, y + barHeight };
    HBRUSH bg = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdc, &rect, bg);
    DeleteObject(bg);

    rect.top = y + barHeight - fill;
    HBRUSH fillBrush = CreateSolidBrush(RGB(0, 255, 0));
    FillRect(hdc, &rect, fillBrush);
    DeleteObject(fillBrush);
}
