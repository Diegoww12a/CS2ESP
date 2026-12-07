#pragma once
#include <windows.h>

struct Vector3 {
    float x, y, z;
    Vector3() : x(0), y(0), z(0) {}
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
};

struct Matrix4x4 {
    float m[4][4];
};

class Math {
public:
    static bool WorldToScreen(const Vector3& world, Vector3& screen, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight);
};
