#pragma once

#include <string>
#include <vector>

// Структура для хранения считанной карты глубины
struct DepthMap {
    int width;
    int height;
    // Массив значений глубины
    std::vector<double> values;
    double minDepth;
    double maxDepth;
};
// Объявление функции чтения файла .dat
DepthMap readDAT(const std::string & filename); 
