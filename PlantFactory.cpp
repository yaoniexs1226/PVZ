#include "PlantFactory.h"
#include "Plant.h"

std::unique_ptr<Plant> PlantFactory::createPlant(PlantType type, int row, int col) {
    switch (type) {
    case PLANT_PEASHOOTER:
        return std::make_unique<Peashooter>(row, col);
    case PLANT_SUNFLOWER:
        return std::make_unique<Sunflower>(row, col);
    case PLANT_WALLNUT:
        return std::make_unique<Wallnut>(row, col);
    case PLANT_SNOWPEA:
        return std::make_unique<SnowPea>(row, col);
    case PLANT_CHERRYBOMB:
        return std::make_unique<CherryBomb>(row, col);
    case PLANT_POTATOMINE:
        return std::make_unique<PotatoMine>(row, col);
    default:
        return nullptr;
    }
}
