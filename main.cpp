#include <iostream>
#include "DepthMap.h"
#include "Mesh.h"
#include "Exporter.h"
#include "Renderer.h"
#include "Config.h"

int main(int argc, char* argv[]) {
    try {
        // Загрузка конфигурации
        std::string configFile = argc > 1 ? argv[1] : "config.json";
        Config cfg = loadConfig(configFile);

        std::cout << "Загрузка карты глубины: " << cfg.inputFile << std::endl;
        DepthMap map = readDAT(cfg.inputFile);

        std::vector<int> indices;
        Mesh mesh = buildMesh(map, indices);
        triangulate(mesh, indices, map.width, map.height);
        
        // Расчет нормалей для корректного освещения
        calculateNormals(mesh);

        if (mesh.triangles.empty())
            throw std::runtime_error("Не удалось построить поверхность.");

        // Экспорт в зависимости от формата
        std::cout << "Экспорт в формат: " << cfg.outputFormat << std::endl;
        if (cfg.outputFormat == "obj") {
            exportOBJ(mesh, cfg.outputFile);
        } else if (cfg.outputFormat == "ply") {
            exportPLY(mesh, cfg.outputFile);
        } else if (cfg.outputFormat == "stl") {
            exportSTL(mesh, cfg.outputFile);
        } else {
            throw std::runtime_error("Неподдерживаемый формат экспорта.");
        }

        // Визуализация
        showMesh(mesh, cfg);

    } catch (const std::exception& e) {
        std::cerr << "\nОШИБКА: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}