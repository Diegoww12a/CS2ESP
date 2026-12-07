#pragma once
#include <cmath>

struct Vector2 { float x{}, y{}; };
struct Vector3 { float x{}, y{}, z{}; };
struct Matrix4x4 { float m[4][4]{}; };

namespace Math {
    inline bool WorldToScreen(const Vector3& world, Vector2& screen, const Matrix4x4& matrix, int width, int height) {
        float clipX = world.x * matrix.m[0][0] + world.y * matrix.m[0][1] + world.z * matrix.m[0][2] + matrix.m[0][3];
        float clipY = world.x * matrix.m[1][0] + world.y * matrix.m[1][1] + world.z * matrix.m[1][2] + matrix.m[1][3];
        float clipW = world.x * matrix.m[3][0] + world.y * matrix.m[3][1] + world.z * matrix.m[3][2] + matrix.m[3][3];
        if (!std::isfinite(clipX) || !std::isfinite(clipY) || !std::isfinite(clipW) || clipW <= 0.01f) return false;
        float ndcX = clipX / clipW, ndcY = clipY / clipW;
        screen.x = width * 0.5f * (1.0f + ndcX);
        screen.y = height * 0.5f * (1.0f - ndcY);
        return std::isfinite(screen.x) && std::isfinite(screen.y);
    }
}
