#pragma once

namespace FlowerSim {

class Camera {
public:
    Camera();

    void apply() const;
    void orbit(float deltaYawDeg, float deltaPitchDeg);
    void zoom(float deltaDistance);
    void pan(float forwardDelta, float rightDelta, float upDelta = 0.0f);
    void reset();

    void setTopView(bool enabled);
    bool isTopView() const;

    void setFreeFly(bool enabled);
    bool isFreeFly() const { return freeFly_; }

    // Continuous movement input. Call update() once per frame.
    void setMoveInput(float forward, float right, float up);
    void setMoveBoost(bool enabled);
    void update(float dt);

    // Unprojects screen coordinates (top-left origin) onto the y = planeY ground plane.
    bool screenToGround(int mouseX, int mouseY, float planeY,
                        float& outX, float& outZ) const;

    float getYaw() const { return yaw_; }
    float getPitch() const { return freeFly_ ? freePitch_ : pitch_; }
    float getDistance() const { return distance_; }
    void getEye(float& outX, float& outY, float& outZ) const;

private:
    float yaw_;
    float pitch_;
    float distance_;
    float targetX_;
    float targetY_;
    float targetZ_;
    float savedYaw_;
    float savedPitch_;
    float savedDistance_;
    float savedTargetX_;
    float savedTargetY_;
    float savedTargetZ_;

    bool freeFly_;
    float freePitch_;
    float savedFreePitch_;
    float eyeX_;
    float eyeY_;
    float eyeZ_;

    float velX_;
    float velY_;
    float velZ_;
    float moveForward_;
    float moveRight_;
    float moveUp_;
    float moveSpeedScale_;

    void computeEyePosition(float& eyeX, float& eyeY, float& eyeZ) const;
};

} // namespace FlowerSim
