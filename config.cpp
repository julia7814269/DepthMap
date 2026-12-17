#include "Config.h"
#include "json.hpp"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

Config loadConfig(const std::string& filename) {
    Config cfg;
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "Не удалось открыть " << filename << ". Используются значения по умолчанию." << std::endl;
        return cfg;
    }

    // Чтение из файла конфигурации
    json j;
    file >> j;

    cfg.inputFile = j.value("input_file", "DepthMap_10.dat");
    cfg.outputFile = j.value("output_file", "output.obj");
    cfg.outputFormat = j.value("output_format", "obj");
    cfg.reflectionModel = j.value("reflection_model", "blinn-phong");
    cfg.saveBmp = j.value("save_bmp", false);

    auto light = j["light"];
    cfg.lightDir[0] = light.value("dir_x", 0.0f);
    cfg.lightDir[1] = light.value("dir_y", 0.0f);
    cfg.lightDir[2] = light.value("dir_z", -1.0f);

    auto cam = j["camera"];
    cfg.cameraPos[0] = cam.value("pos_x", 0.0f);
    cfg.cameraPos[1] = cam.value("pos_y", -0.3f);
    cfg.cameraPos[2] = cam.value("pos_z", 1.3f);

    return cfg;
}