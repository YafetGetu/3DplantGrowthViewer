#pragma once

#include "../Graphics/Animation.h"
#include <memory>
#include <string>
#include <vector>

namespace FlowerSim {

enum class FlowerSpecies {
    Rose = 0,
    Sunflower = 1,
    Tulip = 2,
    Daisy = 3,
    Lavender = 4,
    Lily = 5
};

struct SpeciesMetadata {
    FlowerSpecies species;
    const char* name;
    float growthSpeed;   // progress per second at full sun & water
    float maxHeight;     // world units
    std::vector<ColorRGB> palette;
};

class Flower {
public:
    Flower(int id, FlowerSpecies species, float x, float z);
    virtual ~Flower() = default;

    void update(float dt, float sunlight);
    void render(float timeSec) const;
    void setLightPosition(float lx, float ly, float lz);

    void water(float amount = 0.45f);
    void setColor(const ColorRGB& color);
    void setColorIndex(int idx);
    void cycleColor();

    int getId() const { return id_; }
    FlowerSpecies getSpecies() const { return species_; }
    const char* getSpeciesName() const;
    float getX() const { return x_; }
    float getZ() const { return z_; }
    float getGrowthProgress() const { return growthProgress_; }
    GrowthStage getStage() const { return Anim::stageFromProgress(growthProgress_); }
    float getWaterLevel() const { return waterLevel_; }
    float getGrowthSpeed() const;
    float getCurrentHeight() const;
    bool isPausedByWater() const { return isPausedByWater_; }
    bool isSelected() const { return selected_; }
    void setSelected(bool sel) { selected_ = sel; }
    const ColorRGB& getColor() const { return color_; }
    int getColorIndex() const { return colorIndex_; }
    float getOpenFactor() const { return openFactor_; }
    float getDayFactor() const { return dayFactor_; }
    float getHeadYawDeg() const { return headYawDeg_; }
    float getHeadPitchDeg() const { return headPitchDeg_; }

    static const SpeciesMetadata& getMetadata(FlowerSpecies species);
    static std::unique_ptr<Flower> create(int id, FlowerSpecies species, float x, float z);

protected:
    // Each species implements its own progressive animated 3D model
    virtual void renderSpecies(float stemT, float leafT, float budT,
                               float bloomT, float timeSec) const = 0;

    // Day/night & species-specific behavioral hooks
    virtual float getTargetOpenFactor(float sunlight) const;
    virtual float getOpenCloseRate() const { return 0.55f; }
    virtual void updateSpeciesBehavior(float dt, float sunlight);

    void getLocalLightDir(float& outX, float& outY, float& outZ) const;
    static float wrapAngleDeg(float deg);

    // Shared procedural 3D building blocks (DRY)
    static void drawCylinderSegment(float rBottom, float rTop, float height, int slices = 10);
    static void drawSegmentedStem(float height, float rBase, float rTop,
                                  float swayX, float swayZ,
                                  float r, float g, float b, int segments = 6);
    static void drawLeaf(float length, float width, float bendDeg,
                         float r, float g, float b);
    static void drawCurvedPetal(float length, float width, float cupDeg,
                                float tipCurlDeg, float r, float g, float b,
                                float baseShade = 0.85f, float concav = 0.14f);
    static void drawSphereScaled(float rx, float ry, float rz, int slices = 12, int stacks = 10);
    static void drawSeedMound(float seedVisibleT, float sproutT);

    ColorRGB getHydratedColor() const;
    void getGreenColor(float& r, float& g, float& b, float baseR, float baseG, float baseB) const;

    int id_;
    FlowerSpecies species_;
    float x_;
    float z_;
    float growthProgress_;
    float waterLevel_;
    ColorRGB color_;
    int colorIndex_;
    float rotationY_;
    float windPhase_;
    bool isPausedByWater_;
    bool selected_;
    float sunlight_;
    float dayFactor_;
    float openFactor_;
    float lightDirX_;
    float lightDirY_;
    float lightDirZ_;
    float headYawDeg_;
    float headPitchDeg_;
};

} // namespace FlowerSim
