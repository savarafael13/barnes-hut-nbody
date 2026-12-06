#pragma once
#include "sim/particle_system.hpp"
#include "sim/octree.hpp"

struct ViewCamera {
    float yaw = 0.0f;
    float pitch = 0.6f;
    float zoom = 100.0f;
    float pan_x = 0.0f;
    float pan_y = 0.0f;
    bool auto_orbit = false; // toggled with A inside updateCamera


};
// Holds viewer/simulation runtime toggles so main.cpp stays free of input logic
struct AppState {
    int preset = 1;       // 1 = colliding galaxies, 2 = single disk
    int vis_mode = 0;     // 0 = off, 1 = octree grid, 2 = BH walk lines, 3 = both
    bool paused = false;
    bool show_hud = true;
    float theta = 0.75f;
    float dt = 0.005f;
};


void drawParticles(const ParticleSystem& ps , const ViewCamera& cam);

void updateCamera(ViewCamera& cam);

// Projects a 3D world point (wx, wy, wz) into 2D screen pixels (sx, sy)
// using the camera's yaw, pitch, zoom, and pan.
void projectPoint(float wx, float wy, float wz,
                  const ViewCamera& cam, float half_w, float half_h,
                  float& sx, float& sy);

void drawHUD(std::size_t n, float theta, bool paused);

//mode: 0 = off 1 = octree grid , 2 = single particle bh walk , 3 = both
void drawOctreeOverlay(const Octree& tree , const ParticleSystem& ps , const ViewCamera& cam , int mode, float theta);

void handleInput(AppState& app, ParticleSystem& ps, Octree& tree);
