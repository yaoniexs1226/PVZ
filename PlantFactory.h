#pragma once

#include <memory>
#include "Game.h"

class Plant;

class PlantFactory {
public:
    static std::unique_ptr<Plant> createPlant(PlantType type, int row, int col);
};
