#include <raylib.h>
#include "render/render.hpp"
#include "sim/particle_system.hpp"

void drawParticles(const ParticleSystem& ps) {
    std::size_t n = ps.pos_x.size();
    for (std::size_t i=0; i<n;i++) {
        float sx = 640.0f + ps.pos_x[i] * 30.0f;
        float sy = 360.0f + ps.pos_y[i] * 30.0f;
        DrawCircle(sx,sy,1.0f,WHITE);
    }
}
