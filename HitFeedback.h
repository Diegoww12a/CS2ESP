#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "Draw.h"
#include "EntityList.h"
#include "Settings.h"
#include "Math.h"

// Indicador de alvo fora da tela, convertido do projeto AI_INTERNAL para o
// caminho externo. Le só o que o ESP já leu: origem/osso do alvo e a matriz.
class HitFeedback
{
public:
    void Reset() {}

    void DrawOffscreen(::Draw &draw, EntityList &list, const Matrix4x4 &view, int sw, int sh,
                       const Vector3 &localPos, bool haveLocal)
    {
        if (!Settings::Offscreen::enabled || !haveLocal)
            return;

        const int size = std::clamp(Settings::Offscreen::size, 8, 32);
        const float margin = std::clamp(Settings::Offscreen::margin, 8.0f, 160.0f);
        const float cx = (float)sw * 0.5f, cy = (float)sh * 0.5f;
        const float x0 = margin, x1 = (float)sw - margin;
        const float y0 = margin, y1 = (float)sh - margin;
        if (x1 <= x0 || y1 <= y0)
            return;

        for (const Entity &e : list.Get())
        {
            if (!e.pawn || e.health <= 0 || e.health > 100)
                continue;
            if (!Settings::General::deathmatch)
            {
                const int localTeam = list.LocalTeam();
                if (localTeam <= 0 || e.team <= 0 || e.team == localTeam)
                    continue;
            }

            Vector3 world = e.position;
            if (e.headValid)
                world = e.headPos;
            else
                world.z += 64.0f;

            Vector2 sp{};
            bool behind = false;
            if (!Project(world, view, sw, sh, sp, behind))
                continue;

            if (!behind && sp.x >= x0 && sp.x <= x1 && sp.y >= y0 && sp.y <= y1)
                continue; // esta na tela: o ESP ja cuida dele

            float dx = sp.x - cx, dy = sp.y - cy;
            if (behind)
            {
                dx = -dx;
                dy = -dy;
            }
            const float len = std::sqrt(dx * dx + dy * dy);
            if (!std::isfinite(len) || len < 0.001f)
            {
                dx = 0.0f;
                dy = -1.0f;
            }
            else
            {
                dx /= len;
                dy /= len;
            }

            float t = 1e9f;
            if (std::fabs(dx) > 0.0001f)
                t = std::min(t, ((dx > 0 ? x1 : x0) - cx) / dx);
            if (std::fabs(dy) > 0.0001f)
                t = std::min(t, ((dy > 0 ? y1 : y0) - cy) / dy);
            if (!std::isfinite(t) || t <= 0.0f || t > 1e6f)
                continue;

            const int ax = (int)std::lround(cx + dx * t);
            const int ay = (int)std::lround(cy + dy * t);

            const std::uint32_t color = Settings::Offscreen::color;
            const float px = -dy, py = dx;
            const int tipX = (int)std::lround(ax + dx * size * 0.55f);
            const int tipY = (int)std::lround(ay + dy * size * 0.55f);
            const int b1x = (int)std::lround(ax + px * size * 0.42f - dx * size * 0.30f);
            const int b1y = (int)std::lround(ay + py * size * 0.42f - dy * size * 0.30f);
            const int b2x = (int)std::lround(ax - px * size * 0.42f - dx * size * 0.30f);
            const int b2y = (int)std::lround(ay - py * size * 0.42f - dy * size * 0.30f);

            draw.Line(tipX, tipY, b1x, b1y, color, 2);
            draw.Line(tipX, tipY, b2x, b2y, color, 2);
            draw.Line(b1x, b1y, b2x, b2y, draw.ScaleAlpha(color, 150), 1);

            char dist[16]{};
            std::snprintf(dist, sizeof(dist), "%dm",
                          std::max(0, (int)std::lround(Distance(e.position, localPos))));
            const int lt = std::max(8, size - 4);
            const float bx = ax - dx * (float)size;
            const float by = ay - dy * (float)size;
            draw.TxtCenter((int)std::lround(bx), (int)std::lround(by) - lt / 2, dist,
                           draw.ScaleAlpha(color, 220), lt, 600, true);
        }
    }

private:
    static float Distance(const Vector3 &a, const Vector3 &b)
    {
        const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    // Projecao que aceita alvo atras da camera (clipW negativo) para a seta.
    static bool Project(const Vector3 &world, const Matrix4x4 &m, int sw, int sh, Vector2 &out, bool &behind)
    {
        const float cx = world.x * m.m[0][0] + world.y * m.m[0][1] + world.z * m.m[0][2] + m.m[0][3];
        const float cy = world.x * m.m[1][0] + world.y * m.m[1][1] + world.z * m.m[1][2] + m.m[1][3];
        const float cw = world.x * m.m[3][0] + world.y * m.m[3][1] + world.z * m.m[3][2] + m.m[3][3];
        behind = cw <= 0.01f;
        if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(cw) || std::fabs(cw) < 0.0001f)
            return false;
        const float nx = cx / cw, ny = cy / cw;
        out.x = (float)sw * 0.5f * (1.0f + nx);
        out.y = (float)sh * 0.5f * (1.0f - ny);
        return std::isfinite(out.x) && std::isfinite(out.y);
    }
};
