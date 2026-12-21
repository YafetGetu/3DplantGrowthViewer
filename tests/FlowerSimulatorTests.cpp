#include "../FlowerSimulator/Flowers/Flower.h"
#include "../FlowerSimulator/Flowers/Sunflower.h"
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

    // Moving sun azimuth sweeps from East (+X) to West (-X)
    light.setSunAzimuth(0.05f);
    float ex = 0.0f, ey = 0.0f, ez = 0.0f;
    light.getCelestialPosition(ex, ey, ez);
    assert(ex > 0.0f);

    light.setSunAzimuth(0.95f);
    float wx = 0.0f, wy = 0.0f, wz = 0.0f;
    light.getCelestialPosition(wx, wy, wz);
    assert(wx < 0.0f);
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

static void testCameraVerticalAndFreeFly() {
    Camera cam;
    float x0 = 0.0f, y0 = 0.0f, z0 = 0.0f;
    cam.getEye(x0, y0, z0);

    // Orbit mode vertical movement (up/down)
    cam.setMoveInput(0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 10; ++i) {
        cam.update(0.05f);
    }
    float x1 = 0.0f, y1 = 0.0f, z1 = 0.0f;
    cam.getEye(x1, y1, z1);
    assert(y1 > y0 + 0.1f);

    // Free-fly mode: vertical & forward 3D movement + full pitch look
    cam.setFreeFly(true);
    assert(cam.isFreeFly());
    cam.orbit(0.0f, 40.0f); // look upward
    assert(cam.getPitch() > 0.0f);

    float fx0 = 0.0f, fy0 = 0.0f, fz0 = 0.0f;
    cam.getEye(fx0, fy0, fz0);
    cam.setMoveInput(0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 10; ++i) {
        cam.update(0.05f);
    }
    float fx1 = 0.0f, fy1 = 0.0f, fz1 = 0.0f;
    cam.getEye(fx1, fy1, fz1);
    assert(fy1 > fy0 + 0.2f);
}

static void testRoseAndLilyStayOpenDayAndNight() {
    auto rose = Flower::create(1, FlowerSpecies::Rose, 0.0f, 0.0f);
    auto lily = Flower::create(2, FlowerSpecies::Lily, 1.0f, 0.0f);

    for (int i = 0; i < 10; ++i) {
        rose->update(0.5f, 0.90f);
        lily->update(0.5f, 0.90f);
    }
    assert(std::abs(rose->getOpenFactor() - 1.0f) < 1e-4f);
    assert(std::abs(lily->getOpenFactor() - 1.0f) < 1e-4f);

    for (int i = 0; i < 10; ++i) {
        rose->update(0.5f, 0.04f);
        lily->update(0.5f, 0.04f);
    }
    assert(std::abs(rose->getOpenFactor() - 1.0f) < 1e-4f);
    assert(std::abs(lily->getOpenFactor() - 1.0f) < 1e-4f);
}

static void testTulipAndDaisyOpenDayCloseNightGradually() {
    auto tulip = Flower::create(1, FlowerSpecies::Tulip, 0.0f, 0.0f);
    auto daisy = Flower::create(2, FlowerSpecies::Daisy, 1.0f, 0.0f);

    tulip->update(0.5f, 0.90f);
    daisy->update(0.5f, 0.90f);
    assert(tulip->getOpenFactor() > 0.95f);
    assert(daisy->getOpenFactor() > 0.95f);

    // Gradual closing at night: after 0.5s it is closing, not instant 0
    tulip->update(0.5f, 0.04f);
    daisy->update(0.5f, 0.04f);
    assert(tulip->getOpenFactor() < 0.95f && tulip->getOpenFactor() > 0.15f);
    assert(daisy->getOpenFactor() < 0.95f && daisy->getOpenFactor() > 0.15f);

    // After several seconds at night, both are closed
    for (int i = 0; i < 10; ++i) {
        tulip->update(0.5f, 0.04f);
        daisy->update(0.5f, 0.04f);
    }
    assert(tulip->getOpenFactor() < 0.10f);
    assert(daisy->getOpenFactor() < 0.05f);

    // Reopening in daytime light
    for (int i = 0; i < 10; ++i) {
        tulip->update(0.5f, 0.90f);
        daisy->update(0.5f, 0.90f);
    }
    assert(tulip->getOpenFactor() > 0.95f);
    assert(daisy->getOpenFactor() > 0.95f);
}

static void testSunflowerHeliotropismAndMaturity() {
    auto sfPtr = Flower::create(1, FlowerSpecies::Sunflower, 0.0f, 0.0f);
    auto* sf = dynamic_cast<Sunflower*>(sfPtr.get());
    assert(sf != nullptr);

    // Grow into young budding/early-blooming stage (between 0.55 and 0.96)
    while (sf->getGrowthProgress() < 0.72f) {
        sf->water(1.0f);
        sf->update(1.0f, 0.92f);
    }
    assert(sf->isTrackingSun());

    // Place sun in the West (-X) during day: young head rotates toward -90 deg
    sf->setLightPosition(-20.0f, 12.0f, 0.0f);
    for (int i = 0; i < 16; ++i) {
        sf->water(1.0f);
        sf->update(0.5f, 0.92f);
    }
    assert(sf->getHeadYawDeg() < -60.0f);

    // At night, young head repositions toward East (+90 deg)
    for (int i = 0; i < 20; ++i) {
        sf->update(0.5f, 0.04f);
    }
    assert(sf->getHeadYawDeg() > 60.0f);

    // Even at full bloom, sunflower keeps following sun when moved
    while (sf->getGrowthProgress() < 1.0f) {
        sf->water(1.0f);
        sf->update(1.0f, 0.92f);
    }
    assert(sf->isTrackingSun());
    sf->setLightPosition(-20.0f, 12.0f, 0.0f);
    for (int i = 0; i < 16; ++i) {
        sf->water(1.0f);
        sf->update(0.5f, 0.92f);
    }
    assert(sf->getHeadYawDeg() < -60.0f);
}

static void testLavenderBeesAndButterfliesDayNight() {
    Garden garden;
    std::string err;
    assert(garden.plantFlower(FlowerSpecies::Lavender, 2.0f, 1.0f, 0, &err));

    // Grow lavender so it has flower spikes (>= 0.55)
    for (int i = 0; i < 25; ++i) {
        garden.waterSelected(1.0f);
        garden.update(1.0f, 0.92f, false);
    }
    assert(garden.getDecorations().getActiveBeeCount(0.92f) > 0);
    assert(garden.getDecorations().getActiveButterflyCount(0.92f) > 0);

    // At night, bees and butterflies disappear
    assert(garden.getDecorations().getActiveBeeCount(0.04f) == 0);
    assert(garden.getDecorations().getActiveButterflyCount(0.04f) == 0);
}

int main() {
    testStageTransitions();
    testWaterAndGrowthSystem();
    testGardenPlantingSelectionAndRemoval();
    testDecorations();
    testDayNightCycle();
    testCameraTopView();
    testCameraVerticalAndFreeFly();
    testRoseAndLilyStayOpenDayAndNight();
    testTulipAndDaisyOpenDayCloseNightGradually();
    testSunflowerHeliotropismAndMaturity();
    testLavenderBeesAndButterfliesDayNight();
    std::cout << "All FlowerSimulator unit tests passed." << std::endl;
    return 0;
}
