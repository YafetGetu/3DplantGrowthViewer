#pragma once

#include "../Graphics/Animation.h"
#include <vector>

namespace FlowerSim {

enum class TreeType {
    Oak = 0,
    Pine = 1,
    Birch = 2,
    Blossom = 3,
    Willow = 4,
    Maple = 5
};

struct RockItem {
    float x = 0.0f;
    float z = 0.0f;
    float scale = 1.0f;
    float rotY = 0.0f;
};

struct TreeItem {
    float x = 0.0f;
    float z = 0.0f;
    float scale = 1.0f;
    TreeType type = TreeType::Oak;
};

struct CloudItem {
    float startX = 0.0f;
    float y = 10.5f;
    float z = -12.0f;
    float scale = 1.0f;
    float speed = 0.25f;
    float phase = 0.0f;
};

struct ButterflyItem {
    float centerX = 0.0f;
    float centerZ = 0.0f;
    float baseY = 1.2f;
    float radius = 1.8f;
    float speed = 0.7f;
    float phase = 0.0f;
    ColorRGB color;
};

struct BeeItem {
    float centerX = 0.0f;
    float centerZ = 0.0f;
    float baseY = 1.0f;
    float radius = 0.35f;
    float speed = 2.6f;
    float phase = 0.0f;
};

class Decorations {
public:
    Decorations();

    void resetDefaults();
    void clearAll();

    void addRock();
    void addTree();
    void addButterfly();
    void toggleFence() { fenceEnabled_ = !fenceEnabled_; }
    bool isFenceEnabled() const { return fenceEnabled_; }

    int getRockCount() const { return static_cast<int>(rocks_.size()); }
    int getTreeCount() const { return static_cast<int>(trees_.size()); }
    int getButterflyCount() const { return static_cast<int>(butterflies_.size()); }
    int getCloudCount() const { return static_cast<int>(clouds_.size()); }

    void setLavenderTargets(const std::vector<Vec3>& targets);
    int getActiveBeeCount(float sunlight) const;
    int getActiveButterflyCount(float sunlight) const;

    void update(float dt);
    void render(float timeSec, float sunlight = 0.78f,
                float lightX = 12.0f, float lightY = 12.0f, float lightZ = 7.0f) const;

private:
    bool fenceEnabled_;
    std::vector<RockItem> rocks_;
    std::vector<TreeItem> trees_;
    std::vector<CloudItem> clouds_;
    std::vector<ButterflyItem> butterflies_;
    std::vector<BeeItem> bees_;
    std::vector<Vec3> lavenderTargets_;

    void renderFence() const;
    void renderRock(const RockItem& r) const;
    void renderTree(const TreeItem& t) const;
    void renderMeadowScenery(float timeSec, float sunlight) const;
    void renderFireflies(float timeSec, float sunlight) const;
    void renderCloud(const CloudItem& c, float timeSec, float sunlight,
                     float lightX, float lightY, float lightZ) const;
    void renderButterfly(const ButterflyItem& b, size_t index,
                         float timeSec, float dayFactor) const;
    void renderBee(const BeeItem& bee, float timeSec, float dayFactor) const;
};

} // namespace FlowerSim
