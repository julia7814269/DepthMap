#include <iostream>

#include "DepthMap.h"
#include "Mesh.h"
#include "Exporter.h"
#include "Renderer.h"

int main(int argc, char* argv[]) {
    try {
        std::string input = argc > 1 ? argv[1] : "DepthMap_10.dat";

        std::string output = argc > 2 ? argv[2] : "DepthMap_10.obj";

        DepthMap map = readDAT(input);

        std::vector<int> indices;
        Mesh mesh = buildMesh(map, indices);
        triangulate(mesh, indices, map.width, map.height);

        if (mesh.triangles.empty())
            throw std::runtime_error("Не удалось построить поверхность.");

        exportOBJ(mesh, output);

        showMesh(mesh);
    }
    catch (const std::exception& e) {
        std::cerr << "\nОШИБКА: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}