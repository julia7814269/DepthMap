#include "Mesh.h"

#include <iostream>

Mesh buildMesh(const DepthMap& map, std::vector<int>& indices) {
    Mesh mesh;

    const int w = map.width;
    const int h = map.height;
    const size_t totalPixels = static_cast<size_t>(w) * h;

    // Константы для нормализации глубины
    const double middle = (map.minDepth + map.maxDepth) / 2.0;
    const double range = map.maxDepth - map.minDepth;
    const double invRange = (range > 0.0) ? (1.0 / range) : 0.0;

    // Инициализация карты индексов
    indices.assign(totalPixels, -1);
    mesh.vertices.reserve(totalPixels);

    const float scale = static_cast<float>(std::max(w, h)) / 2.0f;
    const float invScale = 1.0f / scale;
    const float halfW = (w - 1) / 2.0f;
    const float halfH = (h - 1) / 2.0f;
    // Обход пикселей для создания вершин
    for (int row = 0; row < h; ++row) {
        // Расчёт координаты y
        const float y = (halfH - row) * invScale;
        const size_t rowOffset = static_cast<size_t>(row) * w;

        for (int col = 0; col < w; ++col) {
            const size_t pixel = rowOffset + col;
            const double d = map.values[pixel];

            if (d == 0.0 || !std::isfinite(d)) // Пропуск пустых точек
                continue;
            // Расчёт координат x и z и глубины 
            const float x = (col - halfW) * invScale;
            const float z = (range > 0.0) ? static_cast<float>((d - middle) * invRange * 0.7) : 0.0f;
            const float colorDepth = (range > 0.0) ? static_cast<float>((d - map.minDepth) * invRange) : 0.5f;

            indices[pixel] = static_cast<int>(mesh.vertices.size());
            mesh.vertices.push_back({ x, y, z, colorDepth });
        }
    }
    std::cout << "Создано вершин: " << mesh.vertices.size() << '\n';
    return mesh;
}
// Функция расчёта квадрата расстояния между двумя вершинами
static float distanceSquared(const Vertex& a, const Vertex& b) {
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;

    return x * x + y * y + z * z;
}

void triangulate(Mesh& mesh, const std::vector<int>& indices, int width, int height) {
    if (width < 2 || height < 2)
        return;
    // Резервирование памяти под треугольники
    const size_t cells = static_cast<size_t>(width - 1) * (height - 1);
    mesh.triangles.reserve(cells * 2);

    // Обход ячеек сетки
    for (int row = 0; row < height - 1; ++row) {
        const size_t rowTop = static_cast<size_t>(row) * width;
        const size_t rowBottom = rowTop + width;

        for (int col = 0; col < width - 1; ++col) {
            // Индексы текущей ячейки
            const int tl = indices[rowTop + col];
            const int tr = indices[rowTop + col + 1];
            const int bl = indices[rowBottom + col];
            const int br = indices[rowBottom + col + 1];

            const int count = (tl >= 0) + (bl >= 0) + (br >= 0) + (tr >= 0);

            if (count == 4) {
                const Vertex& a = mesh.vertices[tl];
                const Vertex& b = mesh.vertices[bl];
                const Vertex& c = mesh.vertices[br];
                const Vertex& d = mesh.vertices[tr];
                // Разбиение четырёхугольника на два треугольника
                if (distanceSquared(a, c) <= distanceSquared(b, d)) {
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(bl), static_cast<uint32_t>(br) });
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(br), static_cast<uint32_t>(tr) });
                }
                else {
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(bl), static_cast<uint32_t>(tr) });
                    mesh.triangles.push_back({ static_cast<uint32_t>(bl), static_cast<uint32_t>(br), static_cast<uint32_t>(tr) });
                }
            }
            else if (count == 3) { // Построение треугольника по трём доступным углам
                if (tl < 0)
                    mesh.triangles.push_back({ static_cast<uint32_t>(bl), static_cast<uint32_t>(br), static_cast<uint32_t>(tr) });
                else if (bl < 0)
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(br), static_cast<uint32_t>(tr) });
                else if (br < 0)
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(bl), static_cast<uint32_t>(tr) });
                else 
                    mesh.triangles.push_back({ static_cast<uint32_t>(tl), static_cast<uint32_t>(bl), static_cast<uint32_t>(br) });
            }
        }
    }

    std::cout << "Создано треугольников: " << mesh.triangles.size() << '\n';
}

void calculateNormals(Mesh& mesh) {
    // Инициализация нормалей нулями
    for (auto& v : mesh.vertices) {
        v.nx = v.ny = v.nz = 0.0f;
    }

    // Накопление нормалей граней в вершины
    for (const auto& tri : mesh.triangles) {
        const Vertex& v0 = mesh.vertices[tri.a];
        const Vertex& v1 = mesh.vertices[tri.b];
        const Vertex& v2 = mesh.vertices[tri.c];

        // Вектора ребер
        float e1x = v1.x - v0.x, e1y = v1.y - v0.y, e1z = v1.z - v0.z;
        float e2x = v2.x - v0.x, e2y = v2.y - v0.y, e2z = v2.z - v0.z;

        // Векторное произведение (нормаль грани)
        float nx = e1y * e2z - e1z * e2y;
        float ny = e1z * e2x - e1x * e2z;
        float nz = e1x * e2y - e1y * e2x;

        mesh.vertices[tri.a].nx += nx; mesh.vertices[tri.a].ny += ny; mesh.vertices[tri.a].nz += nz;
        mesh.vertices[tri.b].nx += nx; mesh.vertices[tri.b].ny += ny; mesh.vertices[tri.b].nz += nz;
        mesh.vertices[tri.c].nx += nx; mesh.vertices[tri.c].ny += ny; mesh.vertices[tri.c].nz += nz;
    }

    // Нормализация нормалей вершин
    for (auto& v : mesh.vertices) {
        float len = std::sqrt(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
        if (len > 0.0f) {
            v.nx /= len; v.ny /= len; v.nz /= len;
        }
        else {
            v.ny = 1.0f; // Нормаль по умолчанию вверх
        }
    }
}
