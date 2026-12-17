#pragma once

#include "Mesh.h"
#include <string>

// Объявление функций экспорта 
void exportOBJ(const Mesh& mesh, const std::string& filename);
void exportPLY(const Mesh& mesh, const std::string& filename);
void exportSTL(const Mesh& mesh, const std::string& filename);
