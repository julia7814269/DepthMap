#include "DepthMap.h"

#include <fstream>
#include <iostream>

DepthMap readDAT(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if (!file)
        throw std::runtime_error("Не удалось открыть DAT-файл.");
    // Получение размера файла
    std::streamoff fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // Получение размеров карты глубины
    double h, w;

    file.read(reinterpret_cast<char*>(&h), sizeof(double));
    file.read(reinterpret_cast<char*>(&w), sizeof(double));

    if (!file || !std::isfinite(h) || !std::isfinite(w) ||
        h < 1 || w < 1 ||
        std::floor(h) != h || std::floor(w) != w ||
        h > 10000 || w > 10000)
        throw std::runtime_error("Некорректный заголовок DAT.");

    int height = static_cast<int>(h);
    int width = static_cast<int>(w);

    // Расчёт ожидаемого размера массива
    uint64_t count = static_cast<uint64_t>(height) * width;
    uint64_t expectedSize = 16 + count * sizeof(double);

    if (static_cast<uint64_t>(fileSize) != expectedSize)
        throw std::runtime_error("Неверный размер DAT-файла.");

    // Считывание массива 
    std::vector<double> values(count);

    file.read(
        reinterpret_cast<char*>(values.data()),
        static_cast<std::streamsize>(count * sizeof(double))
    );

    if (!file)
        throw std::runtime_error("Ошибка чтения карты глубины.");

    // Поиск минимальной и максимальной глубины среди валидных точек
    double minD = std::numeric_limits<double>::max();
    double maxD = std::numeric_limits<double>::lowest();

    for (double d : values) {
        if (d != 0 && std::isfinite(d)) {
            minD = std::min(minD, d);
            maxD = std::max(maxD, d);
        }
    }

    if (minD == std::numeric_limits<double>::max())
        throw std::runtime_error("Карта не содержит корректных точек.");

    std::cout << "Размер карты: "
        << width << " x " << height << std::endl;

    return { width, height, std::move(values), minD, maxD };
}