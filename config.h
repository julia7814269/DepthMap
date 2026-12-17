#pragma once
#include <string>
#include <vector>

struct Config {
    std::string inputFile;
    std::string outputFile;
    std::string outputFormat; 
    std::string reflectionModel; 

    float lightDir[3] = { 0.0f, 0.0f, -1.0f };
    float lightColor[3] = { 1.0f, 1.0f, 1.0f };
    float cameraPos[3] = { 0.0f, -0.3f, 1.3f };
    float cameraTarget[3] = { 0.0f, 0.0f, 0.0f };
    bool saveBmp = false;  
};
// Объявление функции загрузки конфигурации
Config loadConfig(const std::string& filename);