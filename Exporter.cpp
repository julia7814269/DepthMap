#include "Exporter.h"

#include <fstream>
#include <iomanip>
#include <iostream>

void exportOBJ(const Mesh& mesh, const std::string& filename) {
    std::ofstream file(filename);

    if (!file)
        throw std::runtime_error("Не удалось создать OBJ-файл.");
    // Установка стандартной локали
    file.imbue(std::locale::classic());
    file << std::fixed << std::setprecision(6);

    // Заголовок и имя объекта
    file << "# Depth Map Converter\n";
    file << "o DepthMap\n";
    // Запись координат вершин
    for (const Vertex& v : mesh.vertices)
        file << "v " << v.x << " "
        << v.y << " " << v.z << "\n";
    // Запись индексов треугольников
    for (const Triangle& t : mesh.triangles)
        file << "f " << t.a + 1 << " "
        << t.b + 1 << " "
        << t.c + 1 << "\n";

    if (!file)
        throw std::runtime_error("Ошибка записи OBJ.");

    std::cout << "Модель сохранена: " << filename << std::endl;
}

void exportPLY(const Mesh& mesh, const std::string& filename) {
    std::ofstream file(filename);
    if (!file) throw std::runtime_error("Не удалось создать PLY-файл.");

    // Заголовок файла
    file << "ply\nformat ascii 1.0\n";
    file << "element vertex " << mesh.vertices.size() << "\n";
    file << "property float x\nproperty float y\nproperty float z\n";
    file << "property float nx\nproperty float ny\nproperty float nz\n";
    file << "element face " << mesh.triangles.size() << "\n";
    file << "property list uchar int vertex_indices\n";
    file << "end_header\n";

    // Запись координат вершин и нормалей в файл
    file << std::fixed << std::setprecision(6);
    for (const auto& v : mesh.vertices) {
        file << v.x << " " << v.y << " " << v.z << " " << v.nx << " " << v.ny << " " << v.nz << "\n";
    }
    // Запись треугольников 
    for (const auto& t : mesh.triangles) {
        file << "3 " << t.a << " " << t.b << " " << t.c << "\n";
    }
    std::cout << "Модель сохранена (PLY): " << filename << std::endl;
}

void exportSTL(const Mesh& mesh, const std::string& filename) {
    std::ofstream file(filename);
    if (!file) throw std::runtime_error("Не удалось создать STL-файл.");

    file << std::fixed << std::setprecision(6);
    file << "solid DepthMap\n";
    for (const auto& t : mesh.triangles) {
        const auto& v0 = mesh.vertices[t.a];
        const auto& v1 = mesh.vertices[t.b];
        const auto& v2 = mesh.vertices[t.c];
        // Нормаль грани (нормаль первой вершины)
        file << "  facet normal " << v0.nx << " " << v0.ny << " " << v0.nz << "\n";
        file << "    outer loop\n";
        // Координаты вершин треугольника
        file << "      vertex " << v0.x << " " << v0.y << " " << v0.z << "\n";
        file << "      vertex " << v1.x << " " << v1.y << " " << v1.z << "\n";
        file << "      vertex " << v2.x << " " << v2.y << " " << v2.z << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";
    }
    file << "endsolid DepthMap\n";
    std::cout << "Модель сохранена (STL): " << filename << std::endl;
}