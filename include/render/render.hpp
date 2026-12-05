#pragma once
#include "sim/particle_system.hpp"

struct ViewCamera {
    float yaw = 0.0f;
    float pitch = 0.6f;
    float zoom = 100.0f;
    float pan_x = 0.0f;
    float pan_y = 0.0f;
    bool auto_orbit = false; // toggled with A inside updateCamera


};



void drawParticles(const ParticleSystem& ps , const ViewCamera& cam);

void updateCamera(ViewCamera& cam);

// Projects a 3D world point (wx, wy, wz) into 2D screen pixels (sx, sy)
// using the camera's yaw, pitch, zoom, and pan.
void projectPoint(float wx, float wy, float wz,
                  const ViewCamera& cam, float half_w, float half_h,
                  float& sx, float& sy);

void drawHUD(std::size_t n, float theta, bool paused);

