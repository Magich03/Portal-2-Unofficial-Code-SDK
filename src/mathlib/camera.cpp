#include "mathlib/camera.h"
#include <cmath>
#include <cstring>

void ComputeViewMatrix(matrix3x4_t *view, matrix3x4_t *cameraMatrix, const Camera_t &camera)
{
    const matrix3x4_t alignment(0,0,-1,0, -1,0,0,0, 0,1,0,0);
    AngleMatrix(camera.m_angles, camera.m_origin, *cameraMatrix);
    matrix3x4_t aligned;
    ConcatTransforms(*cameraMatrix, alignment, aligned);
    MatrixInvert(aligned, *view);
}

void ComputeViewMatrix(matrix3x4_t *view, const Camera_t &camera)
{
    matrix3x4_t cameraMatrix;
    ComputeViewMatrix(view, &cameraMatrix, camera);
}

void ComputeViewMatrix(VMatrix *view, const Camera_t &camera)
{
    matrix3x4_t cameraMatrix;
    AngleMatrix(camera.m_angles, camera.m_origin, cameraMatrix);
    VMatrix world(cameraMatrix), rotation, intermediate, aligned;
    MatrixBuildRotationAboutAxis(rotation, Vector(0,0,1), -90);
    MatrixMultiply(world, rotation, intermediate);
    MatrixBuildRotationAboutAxis(rotation, Vector(1,0,0), 90);
    MatrixMultiply(intermediate, rotation, aligned);
    matrix3x4_t inverse;
    MatrixInvert(aligned.As3x4(), inverse);
    *view = VMatrix(inverse);
}

void ComputeProjectionMatrix(VMatrix *projection, float nearZ, float farZ, float fovX, float aspect)
{
    const float tangent = float(std::tan(double(fovX) * (M_PI / 360.0)));
    std::memset(projection->Base(), 0, sizeof(*projection));
    (*projection)[0][0] = 1.0f / tangent;
    (*projection)[1][1] = 1.0f / (tangent / aspect);
    (*projection)[2][2] = farZ / (nearZ-farZ);
    (*projection)[2][3] = nearZ * farZ / (nearZ-farZ);
    (*projection)[3][2] = -1.0f;
}

void ComputeProjectionMatrix(VMatrix *projection, const Camera_t &camera, int width, int height)
{
    ComputeProjectionMatrix(projection, camera.m_flZNear, camera.m_flZFar,
                            camera.m_flFOVX, float(width)/float(height));
}

void ComputeScreenSpacePosition(Vector2D *screen, const Vector &position, const Camera_t &camera, int width, int height)
{
    VMatrix view, projection, worldToProjection;
    ComputeViewMatrix(&view, camera);
    ComputeProjectionMatrix(&projection, camera, width, height);
    MatrixMultiply(projection, view, worldToProjection);
    Vector projected;
    Vector3DMultiplyPositionProjective(worldToProjection, position, projected);
    screen->x = (projected.x+1.0f) * width * 0.5f;
    screen->y = (1.0f-projected.y) * height * 0.5f;
}
