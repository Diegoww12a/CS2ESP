#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cfloat>
#include "Memory.h"
#include "Overlay.h"
#include "Draw.h"
#include "EntityList.h"
#include "Settings.h"
#include "HitFeedback.h"
#include "Menu.h"

// winmm: resolução do timer para 1ms (Sleep(2) deixa de dormir ~15ms).
extern "C" __declspec(dllimport) unsigned int __stdcall timeBeginPeriod(unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall timeEndPeriod(unsigned int);

// ========== OPERADORES PARA Vector3 ==========
inline Vector3 operator+(const Vector3 &a, const Vector3 &b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline Vector3 operator-(const Vector3 &a, const Vector3 &b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline Vector3 operator*(const Vector3 &a, float s)
{
    return {a.x * s, a.y * s, a.z * s};
}
inline Vector3 operator*(float s, const Vector3 &a)
{
    return {a.x * s, a.y * s, a.z * s};
}
inline Vector3 operator/(const Vector3 &a, float s)
{
    return {a.x / s, a.y / s, a.z / s};
}
inline Vector3 &operator+=(Vector3 &a, const Vector3 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}
// =============================================

static float DistanceMeters(const Vector3 &a, const Vector3 &b)
{
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz) / 39.37f;
}

// ========== FUNÇÕES DO AIMBOT ==========
static void NormalizeAngle(Vector3 &angle)
{
    angle.x = std::fmod(angle.x, 360.0f);
    if (angle.x > 180.0f)
        angle.x -= 360.0f;
    if (angle.x < -180.0f)
        angle.x += 360.0f;
    angle.y = std::fmod(angle.y, 360.0f);
    if (angle.y > 180.0f)
        angle.y -= 360.0f;
    if (angle.y < -180.0f)
        angle.y += 360.0f;
    if (angle.x > 89.0f)
        angle.x = 89.0f;
    if (angle.x < -89.0f)
        angle.x = -89.0f;
    angle.z = 0.0f;
}

static Vector3 CalcAngle(const Vector3 &src, const Vector3 &dst)
{
    Vector3 delta = dst - src;
    float length = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (length < 0.001f)
        return {0, 0, 0};
    Vector3 angle;
    angle.x = -std::asin(delta.z / length) * 57.2958f;
    angle.y = std::atan2(delta.y, delta.x) * 57.2958f;
    angle.z = 0.0f;
    NormalizeAngle(angle);
    return angle;
}

static float FovToPixelRadius(float fovDegrees, int viewportHeight)
{
    constexpr float PI = 3.14159265f;
    constexpr float fovYBase = 90.0f;
    const float halfH = (float)viewportHeight * 0.5f;
    const float tanHalfBase = std::tan(fovYBase * 0.5f * PI / 180.0f);
    const float tanHalfTarget = std::tan(std::clamp(fovDegrees, 1.0f, 179.0f) * 0.5f * PI / 180.0f);
    return halfH * (tanHalfTarget / tanHalfBase);
}
// =========================================

static void DrawSkeleton(Draw &draw, const Entity &e, const Matrix4x4 &view, int sw, int sh, int boxX, int boxY, int boxW, int boxH)
{
    if (!e.bonesValid)
        return;

    using Link = std::array<int, 2>;
    static constexpr std::array<Link, 20> terrorist{{{{1, 2}}, {{2, 3}}, {{3, 4}}, {{4, 12}}, {{12, 5}}, {{5, 6}}, {{6, 7}}, {{12, 13}}, {{13, 14}}, {{14, 71}}, {{12, 9}}, {{9, 50}}, {{50, 10}}, {{10, 11}}, {{1, 17}}, {{17, 18}}, {{18, 19}}, {{1, 20}}, {{20, 21}}, {{21, 22}}}};
    static constexpr std::array<Link, 20> counterTerrorist{{{{1, 2}}, {{2, 3}}, {{3, 4}}, {{4, 12}}, {{12, 5}}, {{5, 6}}, {{6, 7}}, {{12, 13}}, {{13, 14}}, {{14, 73}}, {{12, 9}}, {{9, 50}}, {{50, 10}}, {{10, 11}}, {{1, 17}}, {{17, 18}}, {{18, 19}}, {{1, 20}}, {{20, 21}}, {{21, 22}}}};

    struct P
    {
        int x{}, y{};
        bool ok{};
    };
    std::array<P, 74> screen{};

    static constexpr std::array<int, 23> used{{0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 21, 22, 50, 71, 73}};

    for (int idx : used)
    {
        const Vector3 p{e.bones[idx]};
        // osso tem que estar no corpo: joga fora ponto solto no mapa
        const float bx = p.x - e.position.x, by = p.y - e.position.y, bz = p.z - e.position.z;
        if (bx * bx + by * by + bz * bz > 140.0f * 140.0f)
            continue;
        Vector2 sp{};
        if (Math::WorldToScreen(p, sp, view, sw, sh))
            screen[idx] = {(int)std::lround(sp.x), (int)std::lround(sp.y), true};
    }

    // limite só de tela: virar a câmera não pode apagar o esqueleto.
    const int mx = (int)(sw * 0.34f), my = (int)(sh * 0.34f);
    auto sane = [&](int i)
    {
        return i >= 0 && i < 74 && screen[i].ok &&
               screen[i].x >= -mx && screen[i].x <= sw + mx &&
               screen[i].y >= -my && screen[i].y <= sh + my;
    };

    const float maxSegment = std::max(26.0f, boxH * 1.15f);
    const float maxSegmentSq = maxSegment * maxSegment;
    const int style = std::clamp(Settings::Visuals::skeletonStyle, 0, 3);
    const int thick = std::clamp(Settings::Visuals::skeletonThickness, 1, 3);
    const float animSpeed = std::clamp(Settings::Visuals::skeletonAnimSpeed, 0.25f, 3.0f);
    const double seconds = static_cast<double>(GetTickCount64()) / 1000.0;
    const float pulse = 0.5f + 0.5f * std::sin((float)(seconds * 5.5 * animSpeed));
    const auto baseColor = Settings::Visuals::skeletonColor;

    auto validSegment = [&](int a, int b)
    {
        if (!sane(a) || !sane(b))
            return false;
        const float wx = e.bones[a].x - e.bones[b].x;
        const float wy = e.bones[a].y - e.bones[b].y;
        const float wz = e.bones[a].z - e.bones[b].z;
        if (wx * wx + wy * wy + wz * wz > 55.0f * 55.0f)
            return false;
        const float dx = (float)(screen[a].x - screen[b].x);
        const float dy = (float)(screen[a].y - screen[b].y);
        return dx * dx + dy * dy <= maxSegmentSq;
    };

    auto normal = [&](int a, int b)
    {
        draw.Line(screen[a].x, screen[a].y, screen[b].x, screen[b].y, baseColor, thick);
    };
    auto glow = [&](int a, int b)
    {
        draw.Line(screen[a].x, screen[a].y, screen[b].x, screen[b].y,
                  draw.ScaleAlpha(baseColor, 55), std::min(3, thick + 2));
        draw.Line(screen[a].x, screen[a].y, screen[b].x, screen[b].y, baseColor, thick);
    };
    auto pulsing = [&](int a, int b)
    {
        const auto c = draw.ScaleAlpha(baseColor, (int)(105.0f + pulse * 150.0f));
        draw.Line(screen[a].x, screen[a].y, screen[b].x, screen[b].y, c, thick);
    };
    auto tracer = [&](int a, int b, int linkIndex)
    {
        const int ax = screen[a].x, ay = screen[a].y;
        const int bx = screen[b].x, by = screen[b].y;
        draw.Line(ax, ay, bx, by, draw.ScaleAlpha(baseColor, 48), thick);

        constexpr int streaks = 3;
        for (int streak = 0; streak < streaks; ++streak)
        {
            double phase = std::fmod(seconds * (0.55 * animSpeed) +
                                         streak / (double)streaks +
                                         linkIndex * 0.071,
                                     1.0);
            if (((linkIndex + streak) & 1) != 0)
                phase = 1.0 - phase;
            const double tail = 0.20;
            const double t0 = std::clamp(phase - tail, 0.0, 1.0);
            const double t1 = std::clamp(phase, 0.0, 1.0);
            const int x0 = (int)std::lround(ax + (bx - ax) * t0);
            const int y0 = (int)std::lround(ay + (by - ay) * t0);
            const int x1 = (int)std::lround(ax + (bx - ax) * t1);
            const int y1 = (int)std::lround(ay + (by - ay) * t1);
            const int alpha = streak == 0 ? 255 : (streak == 1 ? 205 : 155);
            draw.Line(x0, y0, x1, y1, draw.ScaleAlpha(baseColor, alpha), thick);
        }
    };

    const auto &links = (e.team == 2) ? terrorist : counterTerrorist;
    for (int i = 0; i < (int)links.size(); ++i)
    {
        const int a = links[i][0], b = links[i][1];
        if (!validSegment(a, b))
            continue;
        switch (style)
        {
        case 1:
            glow(a, b);
            break;
        case 2:
            pulsing(a, b);
            break;
        case 3:
            tracer(a, b, i);
            break;
        default:
            normal(a, b);
            break;
        }
    }

    // juntas: articulação legível, sem cara de vareta
    static constexpr std::array<int, 12> joints{{1, 2, 5, 6, 9, 10, 11, 12, 13, 14, 20, 21}};
    const int jr = boxH >= 90 ? 2 : 1;
    for (int idx : joints)
    {
        if (!sane(idx))
            continue;
        draw.Dot(screen[idx].x + 1, screen[idx].y + 1, jr, draw.ScaleAlpha(baseColor, 60));
        draw.Dot(screen[idx].x, screen[idx].y, jr, draw.ScaleAlpha(baseColor, 215));
    }
}

// Silhueta do corpo em ouro: cápsulas sobre os ossos + halo em três passes.
// Substitui o retângulo de preenchimento pelo desenho do personagem.
static void DrawBodyFill(Draw &draw, const Entity &e, const Matrix4x4 &view, int sw, int sh,
                         int boxX, int boxY, int boxW, int boxH)
{
    if (!e.bonesValid || boxH < 14)
        return;

    struct P { int x{}, y{}; bool ok{}; };
    std::array<P, 74> s{};

    static constexpr std::array<int, 21> used{{1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 21, 22, 50, 71}};
    for (int idx : used)
    {
        const Vector3 p{e.bones[idx]};
        const float bx = p.x - e.position.x, by = p.y - e.position.y, bz = p.z - e.position.z;
        if (bx * bx + by * by + bz * bz > 140.0f * 140.0f)
            continue;
        Vector2 sp{};
        if (Math::WorldToScreen(p, sp, view, sw, sh))
            s[idx] = {(int)std::lround(sp.x), (int)std::lround(sp.y), true};
    }

    // limite de tela, não de caixa: panorama rápido não apaga a silhueta
    const int mx = (int)(sw * 0.34f), my = (int)(sh * 0.34f);
    auto ok = [&](int i) {
        return s[i].ok && s[i].x >= -mx && s[i].x <= sw + mx && s[i].y >= -my && s[i].y <= sh + my;
    };

    const float top = (float)boxY, bottom = (float)(boxY + boxH);
    const int bc = (int)((Settings::Fill::bodyColor >> 24) & 255);
    const float invA = bc > 0 ? 255.0f / (float)bc : 1.0f;
    const int cr = std::clamp((int)((((Settings::Fill::bodyColor >> 16) & 255) * invA)), 0, 255);
    const int cg = std::clamp((int)((((Settings::Fill::bodyColor >> 8) & 255) * invA)), 0, 255);
    const int cb = std::clamp((int)(((Settings::Fill::bodyColor & 255) * invA)), 0, 255);
    auto tone = [&](int ya, int yb, int passAlpha) {
        const float t = std::clamp((((float)ya + (float)yb) * 0.5f - top) / std::max(1.0f, bottom - top), 0.0f, 1.0f);
        const int a = (int)((26.0f + 182.0f * std::pow(t, 0.70f)) * (float)passAlpha / 255.0f);
        const int r = std::clamp((int)(cr + (255 - cr) * 0.35f * t), 0, 255);
        const int g = std::clamp((int)(cg + (255 - cg) * 0.35f * t), 0, 255);
        const int b = std::clamp((int)(cb + (255 - cb) * 0.35f * t), 0, 255);
        return draw.Color(r, g, b, a);
    };

    struct Seg { int a, b; float r; };
    static constexpr Seg segs[] = {
        {1, 2, 0.068f}, {2, 3, 0.072f}, {3, 4, 0.074f}, {4, 12, 0.074f},
        {12, 5, 0.045f}, {5, 6, 0.036f}, {6, 7, 0.040f},
        {12, 13, 0.031f}, {13, 14, 0.027f}, {14, 71, 0.023f},
        {12, 9, 0.031f}, {9, 50, 0.027f}, {50, 10, 0.023f}, {10, 11, 0.020f},
        {1, 17, 0.044f}, {17, 18, 0.036f}, {18, 19, 0.030f},
        {1, 20, 0.044f}, {20, 21, 0.036f}, {21, 22, 0.030f},
    };

    const float maxSeg = 55.0f * 55.0f;
    auto segmentOk = [&](const Seg &sg) {
        if (!ok(sg.a) || !ok(sg.b))
            return false;
        const float wx = e.bones[sg.a].x - e.bones[sg.b].x;
        const float wy = e.bones[sg.a].y - e.bones[sg.b].y;
        const float wz = e.bones[sg.a].z - e.bones[sg.b].z;
        return wx * wx + wy * wy + wz * wz <= maxSeg;
    };

    struct Pass { float mult; int alpha; };
    static constexpr Pass passes[] = {{3.0f, 16}, {1.9f, 34}, {1.05f, 130}};
    for (const Pass &ps : passes)
    {
        for (const Seg &sg : segs)
        {
            if (!segmentOk(sg))
                continue;
            const int r = std::max(1, (int)std::lround(boxH * sg.r * ps.mult));
            draw.Capsule(s[sg.a].x, s[sg.a].y, s[sg.b].x, s[sg.b].y, r, tone(s[sg.a].y, s[sg.b].y, ps.alpha));
        }
        if (ok(6))
            draw.Disc(s[6].x, s[6].y, std::max(1, (int)std::lround(boxH * 0.056f * ps.mult)),
                      tone(s[6].y, s[6].y, ps.alpha));
    }
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    // instância única: duas cópias = dois overlays = dois menus no INSERT.
    // A cópia anterior pode estar saindo; tenta por alguns segundos antes de desistir.
    HANDLE instanceMutex = nullptr;
    for (int attempt = 0; attempt < 40; ++attempt)
    {
        instanceMutex = CreateMutexW(nullptr, TRUE, L"Local\\CS2ESP_SingleInstance");
        if (!instanceMutex || GetLastError() != ERROR_ALREADY_EXISTS)
            break;
        CloseHandle(instanceMutex);
        instanceMutex = nullptr;
        Sleep(100);
    }
    if (!instanceMutex)
        return 0;

    // DPI por monitor (v2): mantém o framebuffer no tamanho físico real da tela.
    // Com awareness "system" o bitmap podia ser esticado pelo DWM -> texto pixelado.
    {
        using PSetCtx = BOOL(WINAPI *)(HANDLE);
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        auto setCtx = user32 ? reinterpret_cast<PSetCtx>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")) : nullptr;
        const HANDLE perMonitorV2 = reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-4));
        if (!setCtx || !setCtx(perMonitorV2))
            SetProcessDPIAware();
    }
    // resolução do timer para 1ms: sem isso Sleep(2) dorme ~15ms e o arrasto
    // do menu anda aos saltos.
    timeBeginPeriod(1);
    srand((unsigned)GetTickCount64());
    printf("[CS2ESP] iniciando...\n"); fflush(stdout);
    Settings::Load();
    printf("[CS2ESP] config ok. Procurando cs2.exe...\n"); fflush(stdout);
    Memory mem;
    if (!mem.Attach(L"cs2.exe", L"client.dll"))
    {
        printf("[CS2ESP] ERRO: cs2.exe nao encontrado ou sem permissao (rode como admin).\n"); fflush(stdout);
        MessageBoxW(NULL, L"CS2 nao encontrado.\n\n1. Abra o CS2 primeiro\n2. Rode este .exe como Administrador", L"CS2ESP", MB_OK | MB_ICONWARNING);
        return 0;
    }
    printf("[CS2ESP] CS2 encontrado! Criando overlay...\n"); fflush(stdout);
    Overlay overlay;
    if (!overlay.Create(instance))
    {
        printf("[CS2ESP] ERRO: falha ao criar overlay.\n"); fflush(stdout);
        MessageBoxW(NULL, L"Falha ao criar overlay.", L"CS2ESP", MB_OK | MB_ICONERROR);
        return 0;
    }
    // Prioridade abaixo do normal: o jogo manda. Overlay desenha em 60fps de
    // sobra com prioridade baixa, e o jogo não perde fatia de CPU pro cheat.
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);

    printf("[CS2ESP] Overlay OK! Entre no jogo e aperte INSERT para abrir o menu.\n"); fflush(stdout);

    Draw draw;
    draw.SetBuffer(overlay.Pixels(), overlay.Width(), overlay.Height());
    EntityList entityList;
    HitFeedback feedback;
    Menu menu;
    menu.SetBuffer(overlay.Pixels(), overlay.Width(), overlay.Height());
    bool lastMenuOpen = menu.IsOpen();
    overlay.SetMenuInteractive(lastMenuOpen);

    Vector3 lastViewAngles{};
    float fpsEma = 60.0f;

    while (overlay.Update())
    {
        ULONGLONG nowT = GetTickCount64();

        // Leituras pesadas (entidades/ossos/matriz) num ritmo só; a mira usa
        // o último dado e roda em todo ciclo. RPM em rajada de 400Hz travava
        // as threads do jogo; WPM em passo de 8ms deixava a mira aos pulos.
        const bool aimPoll = Settings::Aimbot::enabled &&
            (GetAsyncKeyState(Settings::Aimbot::key) & 0x8000) != 0 && !menu.IsOpen();

        const ULONGLONG dataMs = aimPoll ? 8 : 16;
        static ULONGLONG lastDataT = 0;
        const bool dataDue = !lastDataT || nowT - lastDataT >= dataMs;
        float dataDt = (float)dataMs / 1000.0f;
        if (dataDue)
        {
            if (lastDataT && nowT > lastDataT)
                dataDt = std::clamp((nowT - lastDataT) / 1000.0f, 0.004f, 0.030f);
            lastDataT = nowT;
        }

        // (mira roda em todo ciclo; o dado pesado é que tem ritmo próprio)

        // O aimbot/trigger rodam em todo ciclo (livres). Só o desenho/present
        // respeita o FPS do overlay — antes o buffer era limpo e redesenhado
        // a cada volta, o que segurava o loop e fazia a mira falhar.
        const int fpsCap = std::clamp(Settings::General::overlayFps, 20, 144);
        static ULONGLONG lastPresentT = 0;
        static ULONGLONG lastRenderT = 0;
        const bool renderFrame = (nowT - lastPresentT >= (ULONGLONG)(1000 / fpsCap));
        if (renderFrame)
        {
            lastPresentT = nowT;
            if (lastRenderT && nowT > lastRenderT)
            {
                const float rdt = (nowT - lastRenderT) / 1000.0f;
                if (rdt > 0.0001f && rdt < 1.0f)
                    fpsEma += ((1.0f / rdt) - fpsEma) * 0.10f;
            }
            lastRenderT = nowT;
            overlay.BeginFrame();
        }
        menu.SetFps(fpsEma);

        menu.AddWheel(overlay.ConsumeWheelDelta());
        menu.UpdateInput();
        if (menu.ShouldPanic())
            break;
        if (menu.IsOpen() != lastMenuOpen)
        {
            lastMenuOpen = menu.IsOpen();
            overlay.SetMenuInteractive(lastMenuOpen);
        }

        static Matrix4x4 view{};
        static bool haveView = false;
        static int dbgStage = 0;

        if (dataDue)
        {
            entityList.Cache(mem);
            if (dbgStage == 0) { printf("[DBG] cache ok\n"); fflush(stdout); dbgStage = 1; }
            const bool wantBody = Settings::Fill::enabled && Settings::Fill::body;
            const bool needBones = wantBody ||
                                   Settings::Visuals::skeleton ||
                                   (Settings::Visuals::snapline && Settings::Visuals::snaplineTarget == 1) ||
                                   (Settings::Aimbot::enabled);
            const bool headOnly = needBones && !wantBody && !Settings::Visuals::skeleton &&
                                  !(Settings::Visuals::snapline && Settings::Visuals::snaplineTarget == 1);
            const bool readWeapon = Settings::Visuals::weapon;
            for (auto &e : entityList.Get())
                e.Update(mem, entityList.ListBase(), needBones, readWeapon, headOnly);
            if (dbgStage == 1) { printf("[DBG] entities ok\n"); fflush(stdout); dbgStage = 2; }

            Matrix4x4 fresh{};
            if (mem.TryRead(mem.client + dwViewMatrix, fresh))
            {
                view = fresh;
                haveView = true;
            }
        }
        if (!haveView)
        {
            menu.Draw();
            overlay.Present();
            Sleep(2);
            continue;
        }

        const int vpW = overlay.Width();
        const int vpH = overlay.Height();
        const float centerX = (float)vpW * 0.5f;
        const float centerY = (float)vpH * 0.5f;

        const float fovRadiusPx = std::clamp(
            FovToPixelRadius((float)Settings::Aimbot::fov, vpH),
            10.0f, (float)vpW * 0.9f);

        // ================================================================
        //  LOCAL EYE — posição real da câmara (corrige crouch/movimento)
        // ================================================================
        static uintptr_t localPawn = 0;
        static Vector3 localPos{};
        static Vector3 localEye{};
        static bool haveEye = false;

        if (dataDue)
        {
            // pawn local direto do cliente: no respawn o ponteiro muda na hora,
            // e o cache de 500ms deixava a mira apontando pra câmara velha
            {
                uintptr_t lp = 0;
                if (mem.TryRead(mem.client + dwLocalPlayerPawn, lp) && lp)
                    localPawn = lp;
                else
                    localPawn = entityList.LocalPawn();
            }
            haveEye = false;

            if (localPawn)
            {
                mem.TryRead(localPawn + m_vOldOrigin, localPos);

                uintptr_t sceneNode{};
                if (mem.TryRead(localPawn + m_pGameSceneNode, sceneNode) && sceneNode)
                {
                    Vector3 absOrigin{};
                    if (mem.TryRead(sceneNode + m_vecAbsOrigin, absOrigin))
                    {
                        Vector3 viewOffset{};
                        if (mem.TryRead(localPawn + m_vecViewOffset, viewOffset))
                        {
                            localEye = absOrigin + viewOffset;
                            haveEye = true;
                        }
                        else
                        {
                            localEye = absOrigin;
                            localEye.z += 64.0f;
                            haveEye = true;
                        }
                    }
                }

                if (!haveEye)
                {
                    Vector3 viewOffset{};
                    mem.TryRead(localPawn + m_vecViewOffset, viewOffset);
                    localEye = localPos + viewOffset;
                    haveEye = true;
                }
            }
        }
        // ================================================================

        // ========== AIMBOT ==========
        // hasTarget sobrevive ao ciclo: a seleção roda no ritmo de dados e a
        // mira mantém o alvo escolhido nos ciclos entre leituras.
        static bool hasTarget = false;
        bool bestChest = false;
        {
            Vector3 viewAngles{};
            if (!mem.TryRead(mem.client + dwViewAngles, viewAngles))
                viewAngles = lastViewAngles;

            const ULONGLONG nowAim = GetTickCount64();
            static ULONGLONG lastAimT = 0;
            float aimDt = (lastAimT && nowAim > lastAimT)
                ? std::clamp((nowAim - lastAimT) / 1000.0f, 0.001f, 0.05f)
                : (1.0f / 60.0f);
            lastAimT = nowAim;

            bool aimbotKey = (GetAsyncKeyState(Settings::Aimbot::key) & 0x8000) != 0;
            if (menu.IsOpen())
                aimbotKey = false;
            // Seleção de alvo é a parte cara (varre entidades, RPM de visibilidade,
            // osso de reserva). Roda só no ritmo de dados. Nos ciclos entre
            // leituras a mira só reposiciona o ponto do alvo já escolhido —
            // é o que segura o frame rate do jogo com o bot colado.
            static Vector3 bestAngle{};
            static Vector3 bestPos{}, bestVel{};
            static float bestSX = 0, bestSY = 0;
            static uintptr_t bestPawn = 0;
            static bool bestChestS = false;
            static uintptr_t lockPawn = 0;

            if (dataDue)
            {
                bestAngle = Vector3{};
                bestPos = bestVel = Vector3{};
                bestSX = bestSY = 0.0f;
                bestPawn = 0;
                bestChestS = false;
                hasTarget = false;
            }

            if (Settings::Aimbot::enabled && aimbotKey && haveEye && dataDue)
            {
                float bestScore = FLT_MAX;
                const int localTeam = entityList.LocalTeam();

                for (const auto &e : entityList.Get())
                {
                    if (!e.pawn || e.pawn == localPawn)
                        continue;
                    if (e.health <= 0 || e.health > 100)
                        continue;
                    if (e.team < 2 || e.team > 3)
                        continue;

                    if (!Settings::General::deathmatch)
                    {
                        if (localTeam <= 0 || e.team == localTeam)
                            continue;
                    }

                    // visibilidade: 0=off 1=time(qualquer um viu) 2=eu (so voce viu)
                    // Se a leitura da mask falhar, NAO bloqueia o alvo: gate so
                    // vale com dado valido em memoria.
                    const int visMode = Settings::Aimbot::visibleMode;
                    if (visMode != 0)
                    {
                        const int slot = entityList.LocalSlot();
                        std::uint32_t mask0 = 0, mask1 = 0;
                        const bool read0 = mem.TryRead(e.pawn + m_entitySpottedState + 0xC, mask0);
                        const bool read1 = mem.TryRead(e.pawn + m_entitySpottedState + 0x10, mask1);
                        const std::uint64_t mask64 = (std::uint64_t)mask0 | ((std::uint64_t)mask1 << 32);
                        if (read0 || read1)
                        {
                            if (visMode == 2)
                            {
                                if (slot >= 1 && slot <= 64 && !(mask64 & (1ULL << (slot - 1))))
                                    continue;
                            }
                            else if (mask64 == 0)
                                continue;
                        }
                    }

                    // velocidade vem do Update (1 leitura por tick de dados)
                    const Vector3 &evel = e.velocity;
                    const float espd = std::sqrt(evel.x * evel.x + evel.y * evel.y + evel.z * evel.z);
                    if (Settings::Aimbot::ignoreStill && espd < 20.0f)
                        continue;

                    Vector3 targetPos{};
                    bool gotBone = false;
                    bool wantChest = false;

                    const ULONGLONG nowBone = GetTickCount64();
                    const bool headFresh = e.headValid && e.headMs && nowBone - e.headMs <= 40;
                    const bool bonesFresh = e.bonesValid && e.boneMs && nowBone - e.boneMs <= 40;

                    int primaryBone = 6, fallbackBone = 7;
                    switch (Settings::Aimbot::hitbox)
                    {
                    case 1: // peito
                        primaryBone = 3;
                        fallbackBone = 6;
                        wantChest = true;
                        break;

                    case 3: // AUTO: cabeça; se o osso falhar, cai no peito
                        primaryBone = 6;
                        fallbackBone = 7;
                        wantChest = true;
                        break;

                    case 2: // cabeça
                    default:
                        primaryBone = 6;
                        fallbackBone = 7;
                        break;
                    }

                    if (bonesFresh)
                    {
                        for (int boneIdx : {primaryBone, fallbackBone})
                        {
                            const Vector3 &b = e.bones[boneIdx];
                            if (b.x == 0.0f && b.y == 0.0f && b.z == 0.0f)
                                continue;
                            targetPos = b;
                            gotBone = true;
                            break;
                        }
                    }
                    // cabeça lida direto: mesmo com o blob de esqueleto falhando,
                    // a mira continua na cabeça do player
                    if (!gotBone && headFresh)
                    {
                        targetPos = e.headPos;
                        gotBone = true;
                        wantChest = false;
                    }
                    if (!gotBone && wantChest && e.boneArrayAddr)
                    {
                        // peito fora do cache — lê direto
                        Vector3 cb{};
                        if (mem.TryRead(e.boneArrayAddr + 3 * 32, cb) &&
                            std::isfinite(cb.x) && std::isfinite(cb.y) && std::isfinite(cb.z) &&
                            (cb.x != 0.0f || cb.y != 0.0f || cb.z != 0.0f))
                        {
                            targetPos = cb;
                            gotBone = true;
                        }
                    }

                    if (gotBone)
                    {
                        // osso tem que estar no corpo: se a cabeça/peito veio de
                        // uma leitura velha, cai pro centro do modelo
                        const float ox = targetPos.x - e.position.x;
                        const float oy = targetPos.y - e.position.y;
                        const float oz = targetPos.z - e.position.z;
                        if (ox * ox + oy * oy + oz * oz > 110.0f * 110.0f)
                            gotBone = false;
                    }
                    if (!gotBone)
                    {
                        targetPos = e.position;
                        targetPos.z += 64.0f;
                    }

                    if (!std::isfinite(targetPos.x) || !std::isfinite(targetPos.y) || !std::isfinite(targetPos.z))
                        continue;

                    const float distMeters = DistanceMeters(targetPos, localEye);
                    const float distInches = distMeters * 39.37f;
                    if (distInches > Settings::Aimbot::maxDistance)
                        continue;
                    if (distMeters < 0.25f)
                        continue;

                    Vector2 targetScreen{};
                    if (!Math::WorldToScreen(targetPos, targetScreen, view, vpW, vpH))
                        continue;

                    const float dx = targetScreen.x - centerX;
                    const float dy = targetScreen.y - centerY;
                    const float distPx = std::sqrt(dx * dx + dy * dy);

                    if (distPx > fovRadiusPx)
                        continue;

                    Vector3 angleToTarget = CalcAngle(localEye, targetPos);

                    if (!std::isfinite(angleToTarget.x) ||
                        !std::isfinite(angleToTarget.y) ||
                        !std::isfinite(angleToTarget.z))
                        continue;

                    // Travar no Alvo: o pawn atual ganha sempre. Sem o limite de
                    // 1.5x FOV o lock oscilava perto da borda e a mira pulava.
                    const float score = (Settings::Aimbot::sticky && e.pawn == lockPawn)
                        ? -1.0f
                        : distPx + distMeters * 0.1f;
                    if (score < bestScore)
                    {
                        bestScore = score;
                        bestAngle = angleToTarget;
                        bestPos = targetPos;
                        bestVel = evel;
                        bestSX = targetScreen.x;
                        bestSY = targetScreen.y;
                        bestPawn = e.pawn;
                        bestChestS = wantChest;
                        hasTarget = true;
                    }
                }
            }
            bestChest = bestChestS;
            if (!hasTarget)
                lockPawn = 0;
            else
                lockPawn = bestPawn;

            // ========== PONTO DE MIRA ==========
            // Direto no osso medido. O filtro anterior extrapolava a posição a
            // cada ciclo em cima de um dado que só muda a cada 15.6ms e puxava
            // de volta 60% na mesma batida — isso é dente de serra, o travando.
            // Agora: osso cru, e lead só com Predict ligado.
            if (hasTarget)
            {
                const float lead = Settings::Aimbot::predict ? 0.012f : 0.0f;
                const Vector3 aimPoint = lead > 0.0f ? bestPos + bestVel * lead : bestPos;
                const Vector3 aimAngle = CalcAngle(localEye, aimPoint);
                if (std::isfinite(aimAngle.x) && std::isfinite(aimAngle.y))
                    bestAngle = aimAngle;
            }

            // Tempo de Resposta: rampa suave em alvo novo (não corta a mira no seco)
            // Tempo de Resposta: conta uma vez por alvo novo. Reapertar a tecla
            // no mesmo pawn não reinicia a espera — era isso que dava tranco.
            static uintptr_t reactPawn = 0;
            static ULONGLONG reactT = 0;
            static ULONGLONG lastSeenT = 0;
            float reactFactor = 1.0f;
            if (Settings::Aimbot::reactionMs > 0)
            {
                const ULONGLONG now = GetTickCount64();
                if (!hasTarget)
                {
                    lastSeenT = now;
                }
                else
                {
                    if (bestPawn != reactPawn)
                    {
                        // espera só quando o alvo é realmente novo. Trocar de
                        // pawn com alvo na mira (flap) não reinicia o tempo.
                        const bool freshAcquire = (lastSeenT == 0) || (now - lastSeenT > 150);
                        reactPawn = bestPawn;
                        reactT = freshAcquire ? now : (now - (ULONGLONG)Settings::Aimbot::reactionMs);
                    }
                    // Rampa sem degrau zero: com t*t o alvo ficava 41ms congelado
                    // e depois saltava — era o "travando + pulo" no player real,
                    // onde o alvo troca com mais frequência que no NPC.
                    const float t = std::clamp((float)(now - reactT) / (float)Settings::Aimbot::reactionMs, 0.0f, 1.0f);
                    reactFactor = 0.25f + 0.75f * t;
                }
            }

            // deriva lenta compartilhada: mão humana não anda em passo constante
            static float humPhase = 0.0f;
            float humDrift = 0.0f;
            if (Settings::Aimbot::humanize)
            {
                humPhase += aimDt * 1.9f;
                if (humPhase > 400.0f) humPhase -= 400.0f;
                humDrift = 0.55f * std::sin(humPhase * 2.3f) + 0.45f * std::sin(humPhase * 5.7f + 1.1f);
            }

            // ========== ANGULO FINAL ==========
            Vector3 finalAngle = hasTarget ? bestAngle : viewAngles;

            if (hasTarget)
            {
                Vector3 delta = finalAngle - viewAngles;
                NormalizeAngle(delta);

                const float tickScale = std::clamp(aimDt * 60.0f, 0.05f, 4.0f);
                // piso alto: em ciclo curto (2ms) tickScale cai a 0.05 e o clamp
                // virava freio — era parte do "travando". Aqui ele só limita
                // flick absurdo, não o acompanhamento normal do alvo.
                const float maxDelta = std::max(8.0f, (float)Settings::Aimbot::maxDelta * tickScale);
                if (std::fabs(delta.x) > maxDelta)
                    delta.x = (delta.x > 0 ? maxDelta : -maxDelta);
                if (std::fabs(delta.y) > maxDelta)
                    delta.y = (delta.y > 0 ? maxDelta : -maxDelta);

                // Régua 1..30. O topo suaviza de verdade: 30 na barra vale ~45
                // de passo efetivo, então o último terço da escala não é decorativo.
                const float nX = (Settings::Aimbot::smooth - 1) / 29.0f;
                const float nY = (Settings::Aimbot::smoothY - 1) / 29.0f;
                const float effX = 1.0f + 44.0f * std::pow(nX, 1.35f);
                const float effY = 1.0f + 44.0f * std::pow(nY, 1.35f);

                const float distDeg = std::sqrt(delta.x * delta.x + delta.y * delta.y);

                // Colado no alvo: para de mexer. Sem isso a deriva vira tremedeira
                // porque ela continua somando mesmo com o erro zerado.
                if (distDeg < 0.30f)
                {
                    finalAngle = bestAngle;
                    NormalizeAngle(finalAngle);
                }
                else if (effX <= 1.0001f && effY <= 1.0001f)
                {
                    finalAngle = viewAngles + delta;
                    NormalizeAngle(finalAngle);
                }
                else
                {
                    // settle: 0 no alvo, 1 longe — o "humano" desliga na chegada
                    const float settle = std::clamp(distDeg / 1.2f, 0.0f, 1.0f);
                    float fractionX = 1.0f - std::pow(1.0f - 1.0f / effX, tickScale);
                    float fractionY = 1.0f - std::pow(1.0f - 1.0f / effY, tickScale);

                    if (Settings::Aimbot::humanize)
                    {
                        // só variação: o "humano" não pode segurar a mira perto do alvo
                        fractionX *= 1.0f + 0.07f * settle * std::sin(humPhase * 11.3f);
                        fractionY *= 1.0f + 0.07f * settle * std::sin(humPhase * 9.7f + 2.1f);
                    }

                    fractionX *= reactFactor;
                    fractionY *= reactFactor;

                    finalAngle.x = viewAngles.x + delta.x * fractionX;
                    finalAngle.y = viewAngles.y + delta.y * fractionY;
                    finalAngle.z = 0.0f;
                    NormalizeAngle(finalAngle);
                }

                if (Settings::Aimbot::humanize)
                {
                    // amplitude cai junto com o erro: perto do alvo a mão fica firme
                    const float amp = std::clamp(distDeg / 1.5f, 0.0f, 1.0f);
                    finalAngle.x += humDrift * 0.018f * amp;
                    finalAngle.y += humDrift * 0.012f * amp;
                }
            }

            // ========== ESCRITA (só com alvo — não briga com teu mouse) ==========
            if (hasTarget && Settings::Aimbot::mouseMode)
            {
                // relativo: soma ao teu movimento em vez de sobrescrever o ângulo
                static float remX = 0, remY = 0;
                const float tickScale = std::clamp(aimDt * 60.0f, 0.05f, 4.0f);
                const float nXm = (Settings::Aimbot::smooth - 1) / 29.0f;
                const float effM = 1.0f + 44.0f * std::pow(nXm, 1.35f);
                float f = ((float)Settings::Aimbot::mfactor / 100.0f) / effM * tickScale;
                float tx = bestSX, ty = bestSY;
                if (Settings::Aimbot::humanize)
                {
                    const float ex = bestSX - centerX, ey = bestSY - centerY;
                    const float settlePx = std::clamp(std::sqrt(ex * ex + ey * ey) / 8.0f, 0.0f, 1.0f);
                    tx += humDrift * 0.32f * settlePx;
                    ty += humDrift * 0.22f * settlePx;
                    f *= 1.0f + 0.07f * settlePx * std::sin(humPhase * 8.3f);
                }
                float mx = (tx - centerX) * f + remX;
                float my = (ty - centerY) * f + remY;
                int ix = (int)mx, iy = (int)my;
                remX = mx - ix; remY = my - iy;
                if (ix || iy) mouse_event(MOUSEEVENTF_MOVE, ix, iy, 0, 0);
                lastViewAngles = viewAngles;
            }
            else if (hasTarget &&
                std::isfinite(finalAngle.x) &&
                std::isfinite(finalAngle.y) &&
                std::isfinite(finalAngle.z) &&
                std::fabs(finalAngle.x) <= 89.0f)
            {
                mem.Write(mem.client + dwViewAngles, finalAngle);
                lastViewAngles = finalAngle;
            }
            else
            {
                lastViewAngles = viewAngles;
            }
            menu.SetAiming(hasTarget);
        if (dbgStage == 2) { printf("[DBG] aim ok\n"); fflush(stdout); dbgStage = 3; }
        }
        // ================================

        // ========== TRIGGERBOT (atira com a mira no inimigo) ==========
        {
            static int trigIdx = 0;
            static ULONGLONG trigT0 = 0, lastTrigShot = 0;
            bool trigActive = Settings::Trigger::enabled && haveEye &&
                ((GetAsyncKeyState(Settings::Aimbot::key) & 0x8000) != 0) && !menu.IsOpen();
            if (trigActive)
            {
                int id = 0;
                mem.TryRead(localPawn + m_iIDEntIndex, id);
                ULONGLONG now = GetTickCount64();
                bool validTgt = false;
                if (id > 0 && id < 8192)
                {
                    uintptr_t te = 0;
                    uintptr_t ce = 0;
                    // índice pode ser pawn direto ou controller
                    if (mem.TryRead(entityList.ListBase() + 8 * ((id & 0x7FFF) >> 9) + 16, ce) && ce &&
                        mem.TryRead(ce + 112 * (id & 0x1FF), te) && te)
                    {
                        int thp = 0; uint8_t ttm = 0;
                        mem.TryRead(te + m_iHealth, thp);
                        mem.TryRead(te + m_iTeamNum, ttm);
                        if (thp > 0 && thp <= 100 && te != localPawn)
                        {
                            int lt = entityList.LocalTeam();
                            if (Settings::General::deathmatch || (lt > 0 && ttm != lt))
                                validTgt = true;
                            else
                            {
                                // pode ser controller: resolve o pawn
                                uint32_t hh = 0;
                                if (mem.TryRead(te + m_hPlayerPawn, hh) && hh)
                                {
                                    uintptr_t pp = ResolveEntityHandle(mem, entityList.ListBase(), hh);
                                    int ph = 0; uint8_t pt = 0;
                                    if (pp && pp != localPawn && mem.TryRead(pp + m_iHealth, ph) &&
                                        mem.TryRead(pp + m_iTeamNum, pt) && ph > 0 && ph <= 100 &&
                                        (Settings::General::deathmatch || (lt > 0 && pt != lt)))
                                        validTgt = true;
                                }
                            }
                        }
                    }
                }
                if (validTgt)
                {
                    if (trigIdx != id) { trigIdx = id; trigT0 = now; }
                    int delay = Settings::Trigger::delayMs + (rand() % 60);
                    if (now - trigT0 >= (ULONGLONG)delay && now - lastTrigShot > 220)
                    {
                        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
                        Sleep(30 + rand() % 40);
                        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
                        lastTrigShot = now;
                    }
                }
                else trigIdx = 0;
            }
            else trigIdx = 0;
        }
        // ================================

        // --- Círculo FOV ---
        if (renderFrame)
        {
        if (Settings::Aimbot::enabled && Settings::Aimbot::showFovCircle &&
            Settings::Aimbot::fov > 0 && Settings::Aimbot::fov < 180)
        {
            draw.Circle((int)centerX, (int)centerY,
                        (int)fovRadiusPx, Settings::Aimbot::fovCircleColor, 1);
        }
        // --- ESP ---
        for (auto &e : entityList.Get())
        {
            if (!e.pawn || e.health <= 0 || e.health > 100)
                continue;
            if (!Settings::General::deathmatch)
            {
                const int localTeam = entityList.LocalTeam();
                if (localTeam <= 0 || e.team <= 0 || e.team == localTeam)
                    continue;
            }

            // caixa: vem dos ossos quando há esqueleto (não some ao virar a câmera),
            // senão da origem do pawn.
            int x = 0, y = 0, w = 0, h = 0;
            bool haveBox = false;
            if (e.bonesValid)
            {
                static constexpr std::array<int, 23> boxBones{{0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 21, 22, 50, 71, 73}};
                float topY = 1e9f, botY = -1e9f, midX = 0.0f;
                int mid = 0;
                for (int idx : boxBones)
                {
                    const Vector3 p{e.bones[idx]};
                    const float dx = p.x - e.position.x, dy = p.y - e.position.y, dz = p.z - e.position.z;
                    if (dx * dx + dy * dy + dz * dz > 140.0f * 140.0f)
                        continue;
                    Vector2 sp{};
                    if (!Math::WorldToScreen(p, sp, view, vpW, vpH))
                        continue;
                    topY = std::min(topY, sp.y);
                    botY = std::max(botY, sp.y);
                    if (idx == 6 || idx == 1)
                    {
                        midX += sp.x;
                        ++mid;
                    }
                }
                const float bh = botY - topY;
                if (mid > 0 && bh >= 10.0f && bh <= vpH * 2.0f)
                {
                    h = (int)std::lround(bh);
                    w = std::max(4, (int)(h * 0.60f));
                    x = (int)std::lround(midX / mid - w * 0.5f);
                    y = (int)std::lround(topY);
                    haveBox = true;
                }
            }
            if (!haveBox)
            {
                Vector3 head = e.position;
                head.z += 72.0f;
                Vector2 feetScreen{}, headScreen{};
                if (!Math::WorldToScreen(e.position, feetScreen, view, vpW, vpH))
                    continue;
                if (!Math::WorldToScreen(head, headScreen, view, vpW, vpH))
                    continue;
                h = static_cast<int>(feetScreen.y - headScreen.y);
                if (h < 8 || h > vpH * 2)
                    continue;
                w = std::max(4, static_cast<int>(h * 0.60f));
                x = static_cast<int>(headScreen.x - w * 0.5f);
                y = static_cast<int>(headScreen.y);
            }
            if (x >= vpW || x + w <= 0 || y >= vpH || y + h <= 0)
                continue;

            const int centerXEsp = x + w / 2;

            if (Settings::Fill::enabled)
            {
                if (Settings::Fill::body)
                    DrawBodyFill(draw, e, view, vpW, vpH, x, y, w, h);
                else if (Settings::Fill::gradient)
                    draw.GradientFilledBox(x, y, w, h, Settings::Fill::topR, Settings::Fill::topG, Settings::Fill::topB, Settings::Fill::bottomR, Settings::Fill::bottomG, Settings::Fill::bottomB, Settings::Fill::fadeMiddle, Settings::Fill::alpha);
                else
                    draw.FilledBox(x, y, w, h, Settings::Fill::topR, Settings::Fill::topG, Settings::Fill::topB, Settings::Fill::alpha);
            }

            if (Settings::Box::enabled)
            {
                const int boxStyle = std::clamp(Settings::Box::style, 0, 2);
                const int thick = std::clamp(Settings::Box::thickness, 1, 3);
                if (boxStyle == 1)
                {
                    draw.CornerBox(x + 1, y + 1, w, h, draw.ScaleAlpha(Settings::Box::outlineColor, 150), thick, false);
                    draw.CornerBox(x, y, w, h, Settings::Box::color, thick, false);
                }
                else if (boxStyle == 2)
                {
                    draw.AnimatedTracerBox(x, y, w, h, Settings::Box::color, Settings::Box::tracerColor, Settings::Box::tracerThickness, Settings::Box::tracerSpeed, Settings::Box::tracerLength, Settings::Box::outline, Settings::Box::outlineColor);
                }
                else
                {
                    // halo de acento, halo preto deslocado, traço do usuário, fio interno
                    draw.Box(x - 1, y - 1, w + 2, h + 2, draw.ScaleAlpha(Settings::Box::color, 34), 1, false);
                    draw.Box(x + 1, y + 1, w, h, draw.ScaleAlpha(Settings::Box::outlineColor, 170), thick, false);
                    draw.Box(x, y, w, h, Settings::Box::color, thick, false);
                    if (w >= 24 && h >= 30)
                        draw.Box(x + 2, y + 2, w - 4, h - 4, draw.ScaleAlpha(Settings::Box::color, 26), 1, false);
                }
            }

            if (Settings::Health::enabled)
            {
                const int barW = std::clamp(std::max(Settings::Health::width, 3 + h / 70), 3, 6);
                draw.HealthBarPro(x - barW - 5, y, h, e.health, e.displayedHealth, barW,
                    draw.Color(Settings::Health::highR, Settings::Health::highG, Settings::Health::highB, Settings::Health::highA),
                    draw.Color(Settings::Health::lowR, Settings::Health::lowG, Settings::Health::lowB, Settings::Health::lowA));
                if (Settings::Health::text && h >= 30)
                {
                    char hp[8]{};
                    std::snprintf(hp, sizeof(hp), "%d", e.health);
                    const int hpPx = h >= 66 ? 13 : 11;
                    draw.TxtRight(x - barW - 9, y + h - hpPx, hp, draw.Color(238, 242, 247, 235), hpPx, 600, true);
                }
            }
            if (Settings::Visuals::armor && e.armor > 0)
                draw.ArmorBarPro(x + w + 5, y, h, e.armor, std::max(2, Settings::Visuals::armorWidth), Settings::Visuals::armorColor);

            if (Settings::Visuals::snapline)
            {
                int startY = vpH - 2;
                if (Settings::Visuals::snaplinePosition == 1)
                    startY = vpH / 2;
                else if (Settings::Visuals::snaplinePosition == 2)
                    startY = 2;

                Vector3 snapWorld = e.position;
                if (Settings::Visuals::snaplineTarget == 1)
                {
                    constexpr int headBone = 6;
                    if (e.bonesValid)
                    {
                        const Vector3 follow{
                            e.position.x - e.boneOrigin.x,
                            e.position.y - e.boneOrigin.y,
                            e.position.z - e.boneOrigin.z};
                        snapWorld = {
                            e.bones[headBone].x + follow.x,
                            e.bones[headBone].y + follow.y,
                            e.bones[headBone].z + follow.z};
                    }
                    else
                        snapWorld.z += 72.0f;
                }
                Vector2 snapScreen{};
                if (Math::WorldToScreen(snapWorld, snapScreen, view, vpW, vpH))
                {
                    std::uint32_t snapColor = Settings::Visuals::snaplineColor;
                    if (Settings::Visuals::snaplineStyle == 1)
                    {
                        const float wave = 0.5f + 0.5f * std::sin((float)GetTickCount64() / 1000.0f * 5.0f);
                        snapColor = draw.ScaleAlpha(snapColor, (int)(80 + wave * 175));
                    }
                    draw.FadeLine(vpW / 2, startY, (int)snapScreen.x, (int)snapScreen.y,
                                  draw.ScaleAlpha(snapColor, 18), snapColor);
                }
            }
            if (Settings::Visuals::skeleton)
                DrawSkeleton(draw, e, view, vpW, vpH, x, y, w, h);

            const int namePx = std::clamp((int)std::lround(10.0f + Settings::Visuals::nameScale * 7.0f), 10, 18);
            if (Settings::Visuals::name && e.name[0])
            {
                char label[24]{};
                int n = 0;
                for (; n < 20 && e.name[n]; ++n)
                    label[n] = (char)std::toupper((unsigned char)e.name[n]);
                while (n > 4 && draw.TextW(label, namePx, 600) > std::max(w + 30, 64))
                    label[--n] = 0;
                draw.TxtCenter(centerXEsp, y - namePx - 5, label, Settings::Visuals::nameColor, namePx, 600, true);
            }

            if (Settings::Visuals::weapon && e.weaponId && h >= 34)
            {
                if (const auto *icon = draw.WeaponIconForId(e.weaponId))
                {
                    const auto &sprite = draw.WeaponSpriteForHeight(*icon, h);
                    const int padX = 5, padY = 4;
                    const int bw = sprite.width + padX * 2, bh = sprite.height + padY * 2;
                    const int bx = x + w - bw - 3, by = y + h - bh - 3;
                    draw.Chip(bx + bw / 2, by, bw, bh, 5, draw.Color(4, 6, 8, 150), draw.Color(255, 255, 255, 24));
                    draw.WeaponSpriteCentered(bx + bw / 2, by + padY - 1, sprite,
                                              draw.ScaleAlpha(Settings::Visuals::weaponColor, 225));
                }
            }

            if (Settings::Visuals::distance)
            {
                char dist[16]{};
                std::snprintf(dist, sizeof(dist), "%dm", std::max(0, (int)std::lround(DistanceMeters(e.position, localPos))));
                const int dPx = h >= 66 ? 12 : 11;
                const int dw = draw.TextW(dist, dPx, 600);
                const int chipW = dw + 14, chipH = dPx + 7;
                draw.Chip(centerXEsp, y + h + 5, chipW, chipH, chipH / 2,
                          draw.Color(6, 8, 10, 150), draw.Color(255, 255, 255, 26));
                draw.TxtCenter(centerXEsp, y + h + 5 + (chipH - dPx) / 2, dist,
                               Settings::Visuals::distanceColor, dPx, 600, false);
            }
        }

        // --- RADAR (canto, gira com a mira) ---
        if (Settings::Radar::enabled && localPawn)
        {
            Vector3 va{};
            mem.TryRead(mem.client + dwViewAngles, va);
            const int R = std::clamp(Settings::Radar::size / 2, 40, 160);
            const int m = R + 24;
            int cx = m, cy = vpH - m;
            switch (Settings::Radar::corner & 3)
            {
            case 1: cx = m; cy = m; break;
            case 2: cx = vpW - m; cy = m; break;
            case 3: cx = vpW - m; cy = vpH - m; break;
            default: break;
            }

            draw.RoundFill(cx - R - 12, cy - R - 12, 2 * R + 24, 2 * R + 24, 16, draw.Color(5, 8, 11, 130));
            draw.RoundOutline(cx - R - 12, cy - R - 12, 2 * R + 24, 2 * R + 24, 16, draw.Color(255, 255, 255, 24), 1);
            draw.Txt(cx - R - 4, cy - R - 11, "RADAR", draw.Color(150, 165, 180, 210), 10, 600, false);

            for (int yy = -R; yy <= R; ++yy)
            {
                int hw = (int)std::sqrt((float)(R * R - yy * yy));
                draw.Line(cx - hw, cy + yy, cx + hw, cy + yy, draw.Color(9, 14, 17, 110), 1);
            }
            draw.Circle(cx, cy, R, draw.Color(0, 210, 255, 165), 1);
            draw.Circle(cx, cy, R * 3 / 4, draw.Color(0, 210, 255, 48), 1);
            draw.Circle(cx, cy, R / 2, draw.Color(0, 210, 255, 70), 1);
            draw.Line(cx - R, cy, cx + R, cy, draw.Color(0, 210, 255, 45), 1);
            draw.Line(cx, cy - R, cx, cy + R, draw.Color(0, 210, 255, 45), 1);
            for (int a = 0; a < 4; ++a)
            {
                const float ang = a * 1.5707963f;
                draw.Dot(cx + (int)(std::cos(ang) * (R - 6)), cy + (int)(std::sin(ang) * (R - 6)), 1, draw.Color(0, 210, 255, 95));
            }

            const float yaw = va.y * 3.14159265f / 180.0f;
            const float sy = std::sin(yaw), cyaw = std::cos(yaw);
            const float k = (float)R / (std::max(5, Settings::Radar::range) * 39.37f);
            const int localTeam = entityList.LocalTeam();
            for (auto &e : entityList.Get())
            {
                if (!e.pawn || e.pawn == localPawn || e.health <= 0 || e.health > 100)
                    continue;
                if (!Settings::General::deathmatch)
                {
                    if (localTeam <= 0 || e.team <= 0 || e.team == localTeam)
                        continue;
                }
                float dx = e.position.x - localPos.x, dy = e.position.y - localPos.y;
                float sx = dx * sy - dy * cyaw;
                float sy2 = -(dx * cyaw + dy * sy);
                float px = sx * k, py = sy2 * k;
                float len = std::sqrt(px * px + py * py);
                float maxL = (float)(R - 6);
                if (len > maxL && len > 0.001f) { px *= maxL / len; py *= maxL / len; }
                const int dxp = (int)(cx + px), dyp = (int)(cy + py);
                draw.Dot(dxp + 1, dyp + 1, 2, draw.Color(0, 0, 0, 150));
                draw.Dot(dxp, dyp, 2, len > maxL * 0.9f ? draw.Color(255, 70, 70, 170) : draw.Color(255, 82, 82, 245));
            }
            draw.Line(cx, cy - 7, cx - 5, cy + 5, draw.Color(0, 255, 140, 255), 2);
            draw.Line(cx, cy - 7, cx + 5, cy + 5, draw.Color(0, 255, 140, 255), 2);
            draw.Line(cx - 5, cy + 5, cx + 5, cy + 5, draw.Color(0, 255, 140, 255), 2);
        }

        // --- INDICADOR DE FORA DA TELA ---
        feedback.DrawOffscreen(draw, entityList, view, vpW, vpH, localPos, haveEye);

        if (dbgStage == 3) { printf("[DBG] esp ok\n"); fflush(stdout); dbgStage = 4; }
        menu.Draw();
        if (dbgStage == 4) { printf("[DBG] menu ok\n"); fflush(stdout); dbgStage = 5; }
        overlay.Present();
        static bool firstFrame = true;
        if (firstFrame) { printf("[CS2ESP] primeiro frame apresentado.\n"); fflush(stdout); firstFrame = false; }
        } // renderFrame

        Sleep(aimPoll ? 1 : 2);
    }
    printf("[CS2ESP] loop saiu.\n"); fflush(stdout);
    return 0;
}