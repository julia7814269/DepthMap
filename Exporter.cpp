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

    std::cout << "Модель сохранена: "
        << filename << std::endl;
}