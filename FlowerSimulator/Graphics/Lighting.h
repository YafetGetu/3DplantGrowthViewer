#pragma once

namespace FlowerSim {

class Lighting {
public:
    Lighting();

    void init() const;
    void apply() const;

    // Draws the star field, then the sun (day) or moon (night).
    void renderStars() const;
    void renderSun() const;

    void setSunlight(float level);
    void adjustSunlight(float delta);
    void toggleDayNight();

    // Sun azimuth across the sky: 0.0 = East (+X), 0.5 = Noon (-Z), 1.0 = West (-X)
    void setSunAzimuth(float azimuth);
    void adjustSunAzimuth(float delta);
    float getSunAzimuth() const { return sunAzimuth_; }

    float getSunlight() const { return sunlight_; }
    bool isNight() const;

    // 0.0 = full night, 1.0 = full daylight. Used to cross-fade sky details.
    float getDayFactor() const;

    // World-space position of the visible sun/moon (shared by clouds).
    void getCelestialPosition(float& outX, float& outY, float& outZ) const;

private:
    float sunlight_;
    float sunAzimuth_;

    void celestialAngles(float& outElevAngle, float& outDirX, float& outDirZ) const;
};

} // namespace FlowerSim
