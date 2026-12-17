#pragma once

#include "DepthMap.h"
#include <cstdint>
#include <vector>

// Структура для вершины полигона
struct Vertex {
    float x, y, z;
    float nx, ny, nz; // Нормали вершин
    float depth;
};
// Стругтура треугольника 
struct Triangle {
    uint32_t a, b, c;
};
// Структура полигональной сетки
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
};
// Объявление функции формирования вершин меша
Mesh buildMesh(const DepthMap& map, std::vector<int>& indices);
// Объявление функции триангуляции
void triangulate(
    Mesh& mesh,
    const std::vector<int>& indices,
    int width,
    int height
);
// Функция расчёта нормалей 
void calculateNormals(Mesh& mesh); 