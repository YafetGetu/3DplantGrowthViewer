#include "../FlowerSimulator/Flowers/Flower.h"
#include "../FlowerSimulator/Garden/Garden.h"
#include "../FlowerSimulator/Garden/Soil.h"
#include "../FlowerSimulator/Graphics/Animation.h"
#include "../FlowerSimulator/Graphics/Camera.h"
#include "../FlowerSimulator/Graphics/Lighting.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

using namespace FlowerSim;

static void testStageTransitions() {
    assert(Anim::stageFromProgress(0.00f) == GrowthStage::Seed);
    assert(Anim::stageFromProgress(0.14f) == GrowthStage::Seed);
    assert(Anim::stageFromProgress(0.20f) == GrowthStage::Sprouting);
    assert(Anim::stageFromProgress(0.45f) == GrowthStage::Growing);
    assert(Anim::stageFromProgress(0.75f) == GrowthStage::Budding);
    assert(Anim::stageFromProgress(0.92f) == GrowthStage::Blooming);
    assert(Anim::stageFromProgress(1.50f) == GrowthStage::Blooming);
}

static void testWaterAndGrowthSystem() {
    auto daisy = Flower::create(1, FlowerSpecies::Daisy, 0.0f, 0.0f);
    auto rose = Flower::create(2, FlowerSpecies::Rose, 1.0f, 0.0f);

    float initialDaisy = daisy->getGrowthProgress();
    daisy->update(2.0f, 1.0f);
    rose->update(2.0f, 1.0f);

    // Both grow, and Daisy grows faster than Rose
    assert(daisy->getGrowthProgress() > initialDaisy);
    assert(daisy->getGrowthProgress() > rose->getGrowthProgress());
    assert(!daisy->isPausedByWater());

    // Deplete water completely by simulating without watering
    for (int i = 0; i < 60; ++i) {
        rose->update(1.0f, 1.0f);
    }
    assert(rose->getWaterLevel() <= 0.05f);
    assert(rose->isPausedByWater());

    float pausedProgress = rose->getGrowthProgress();
    rose->update(3.0f, 1.0f);
    assert(std::abs(rose->getGrowthProgress() - pausedProgress) < 1e-6f);

    // Watering resumes growth
    rose->water(0.50f);
    assert(rose->getWaterLevel() > 0.45f);
    assert(!rose->isPausedByWater());
    rose->update(2.0f, 1.0f);
    assert(rose->getGrowthProgress() > pausedProgress);
}

static void testGardenPlantingSelectionAndRemoval() {
    Garden garden;
    int initialCount = garden.getFlowerCount();
    assert(initialCount == 3);

    // Out-of-bounds planting must fail
    std::string err;
    bool ok = garden.plantFlower(FlowerSpecies::Lily, 20.0f, 0.0f, 0, &err);
    assert(!ok);
    assert(!err.empty());

    // Valid planting succeeds
    ok = garden.plantFlower(FlowerSpecies::Lavender, 2.5f, 1.5f, 1, &err);
    assert(ok);
    assert(garden.getFlowerCount() == initialCount + 1);
    assert(garden.getSelectedFlower() != nullptr);
    assert(garden.getSelectedFlower()->getSpecies() == FlowerSpecies::Lavender);
    assert(garden.getSelectedFlower()->getColorIndex() == 1);

    // Planting too close to an existing flower must fail
    ok = garden.plantFlower(FlowerSpecies::Daisy, 2.55f, 1.55f, 0, &err);
    assert(!ok);

    // Color cycling
    garden.cycleSelectedColor();
    assert(garden.getSelectedFlower()->getColorIndex() == 2);

    // Removal
    assert(garden.removeSelected());
    assert(garden.getFlowerCount() == initialCount);
    assert(garden.getSelectedFlower() == nullptr);

    // Reset restores starter garden
    garden.resetGarden();
    assert(garden.getFlowerCount() == 3);
}

static void testDecorations() {
    Decorations deco;
    int r0 = deco.getRockCount();
    int t0 = deco.getTreeCount();
    int b0 = deco.getButterflyCount();
    int c0 = deco.getCloudCount();
    bool f0 = deco.isFenceEnabled();

    assert(c0 > 0);
    assert(t0 == 4); // Oak, Pine, Birch, Blossom starter trees

    deco.addRock();
    deco.addTree();
    deco.addButterfly();
    deco.toggleFence();

    assert(deco.getRockCount() == r0 + 1);
    assert(deco.getTreeCount() == t0 + 1);
    assert(deco.getButterflyCount() == b0 + 1);
    assert(deco.isFenceEnabled() != f0);
}

static void testDayNightCycle() {
    Lighting light;
    light.setSunlight(0.78f);
    assert(!light.isNight());
    assert(light.getDayFactor() > 0.99f);

    light.toggleDayNight();
    assert(light.isNight());
    assert(light.getDayFactor() < 0.01f);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    light.getCelestialPosition(x, y, z);
    assert(y > 0.0f); // moon stays above the horizon

    light.toggleDayNight();
    assert(!light.isNight());
}

static void testCameraTopView() {
    Camera cam;
    assert(!cam.isTopView());
    assert(cam.getPitch() < 90.0f);

    cam.setTopView(true);
    assert(cam.isTopView());
    assert(cam.getPitch() >= 89.9f);

    cam.setTopView(false);
    assert(!cam.isTopView());
    assert(cam.getPitch() < 90.0f);

    cam.orbit(0.0f, 1000.0f);
    assert(cam.getPitch() <= 90.0f);
    assert(cam.isTopView());
}

int main() {
    testStageTransitions();
    testWaterAndGrowthSystem();
    testGardenPlantingSelectionAndRemoval();
    testDecorations();
    testDayNightCycle();
    testCameraTopView();
    std::cout << "All FlowerSimulator unit tests passed." << std::endl;
    return 0;
}
