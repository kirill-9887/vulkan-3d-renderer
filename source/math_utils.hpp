#pragma once
#include <cmath>
#include <numbers>
#include <array>
#include <iostream>
#include <cassert>

namespace math {

static float constexpr PI = std::numbers::pi_v<float>;

// struct Vec3 {
//     float x;
//     float y;
//     float z;

//     float& operator[](size_t index) {
//         assert(index < 3);
//         return (index == 0) ? x : (index == 1) ? y : z;
//     }

//     const float& operator[](size_t index) const {
//         assert(index < 3);
//         return (index == 0) ? x : (index == 1) ? y : z;
//     }
// };

// struct Matrix4 {
//     std::array<float, 16> elems{};
    
//     static Matrix4 Identity() {
//         Matrix4 mat{};
//         mat.elems[0] = mat.elems[5] = mat.elems[10] = mat.elems[15] = 1.0f;
//         return mat;
//     }

//     static Matrix4 Scale(Vec3 scale) {
//         Matrix4 mat = Identity();
//         mat.elems[0] = scale.x;
//         mat.elems[5] = scale.y;
//         mat.elems[10] = scale.z;
//         return mat;
//     }

//     static Matrix4 Translate(Vec3 translate) {
//         Matrix4 mat = Identity();
//         mat.elems[3] = translate.x;
//         mat.elems[7] = translate.y;
//         mat.elems[11] = translate.z;
//         return mat;
//     }

//     static Matrix4 RotateX(float angle) {
//         Matrix4 mat = Identity();
//         float _cos = std::cos(angle);
//         float _sin = std::sin(angle);
//         mat.elems[5] = _cos;
//         mat.elems[6] = -_sin;
//         mat.elems[9] = _sin;
//         mat.elems[10] = _cos;
//         return mat;
//     }

//     static Matrix4 RotateY(float angle) {
//         Matrix4 mat = Identity();
//         float _cos = std::cos(angle);
//         float _sin = std::sin(angle);
//         mat.elems[0] = _cos;
//         mat.elems[2] = -_sin;
//         mat.elems[8] = _sin;
//         mat.elems[10] = _cos;
//         return mat;
//     }

//     static Matrix4 RotateZ(float angle) {
//         Matrix4 mat = Identity();
//         float _cos = std::cos(angle);
//         float _sin = std::sin(angle);
//         mat.elems[0] = _cos;
//         mat.elems[1] = -_sin;
//         mat.elems[4] = _sin;
//         mat.elems[5] = _cos;
//         return mat;
//     }

//     static Matrix4 Perspective(
//         float fovDeg, float aspect,
//         float near, float far
//     ) {
//         Matrix4 mat{};
//         float fovRad = fovDeg * (PI / 180.0f);
//         float f = 1.0f / std::tan(fovRad / 2.0f);
//         mat.elems[0] = f / aspect;
//         mat.elems[5] = f;
//         mat.elems[10] = far / (far - near);
//         mat.elems[11] = -(far * near) / (far - near);
//         mat.elems[14] = 1.0f;
//         return mat;
//     }

//     static Matrix4 Orthographic(
//         float left, float right,
//         float bottom, float top,
//         float near, float far
//     ) {
//         Matrix4 mat{};
//         mat.elems[0] = 2.0f / (right - left);
//         mat.elems[5] = 2.0f / (bottom - top);
//         mat.elems[10] = 1.0f / (far - near);
//         mat.elems[3] = -(right + left) / (right - left);
//         mat.elems[7] = -(bottom + top) / (bottom - top);
//         mat.elems[11] = -near / (far - near);
//         mat.elems[15] = 1.0f;
//         return mat;
//     }
    
//     Matrix4 operator*(const Matrix4& r) const {
//         Matrix4 out;
//         for (int i{}; i < 4; ++i) {
//             for (int j{}; j < 4; ++j) {
//                 out.elems[i * 4 + j] = 
//                     elems[i * 4 + 0] * r.elems[0 * 4 + j] +
//                     elems[i * 4 + 1] * r.elems[1 * 4 + j] +
//                     elems[i * 4 + 2] * r.elems[2 * 4 + j] +
//                     elems[i * 4 + 3] * r.elems[3 * 4 + j];
//             }
//         }
//         return out;
//     }

//     void print() const {
//         for (int i{}; i < 4; ++i) {
//             for (int j{}; j < 4; ++j) {
//                 std::cout << elems[i * 4 + j] << " ";
//             }
//             std::cout << "\n";
//         }
//     }
// };

}  // namespace math