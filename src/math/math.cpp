#include "math.h"

bool Math::WorldToScreen(const Vector3& world, Vector3& screen, const Matrix4x4& viewMatrix, int screenWidth, int screenHeight) {
    float w = viewMatrix.m[3][0] * world.x + viewMatrix.m[3][1] * world.y + viewMatrix.m[3][2] * world.z + viewMatrix.m[3][3];
    if (w < 0.001f) return false;

    float x = viewMatrix.m[0][0] * world.x + viewMatrix.m[0][1] * world.y + viewMatrix.m[0][2] * world.z + viewMatrix.m[0][3];
    float y = viewMatrix.m[1][0] * world.x + viewMatrix.m[1][1] * world.y + viewMatrix.m[1][2] * world.z + viewMatrix.m[1][3];

    screen.x = (screenWidth / 2.0f) * (1.0f + x / w);
    screen.y = (screenHeight / 2.0f) * (1.0f - y / w);
    screen.z = w;
    return true;
}
