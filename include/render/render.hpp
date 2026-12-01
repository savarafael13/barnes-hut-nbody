#pragma once
#include "sim/particle_system.hpp"

struct ViewCamera {
    float yaw = 0.0f;
    float pitch = 0.6f;
    float zoom = 100.0f;


};

void drawParticles(const ParticleSystem& ps , const ViewCamera& cam);

void updateCamera(ViewCamera& cam);