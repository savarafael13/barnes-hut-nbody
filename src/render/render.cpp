#include <raylib.h>
#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include <rlgl.h>
#include <cmath>
#include <algorithm>

void drawParticles(const ParticleSystem& ps , const ViewCamera& cam) {
    std::size_t n = ps.pos_x.size();

    const float size = 1.5f;

    const float cy = std::cos(cam.yaw) , sy = std::sin(cam.yaw);
    const float cp = std::cos(cam.pitch) , sp = std::sin(cam.pitch);

    BeginBlendMode(BLEND_ADDITIVE);
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_QUADS);

    rlTexCoord2f(0.0f,0.0f);


    for (std::size_t i=0; i<n;i++) {
        rlCheckRenderBatchLimit(4);

        //3D rotation ( yaw around z pitch tilt around x )
        float x1 = ps.pos_x[i] * cy - ps.pos_y[i] * sy;
        float y1 = ps.pos_x[i] * sy + ps.pos_y[i] * cy;
        float y2 = y1 * cp - ps.pos_z[i] * sp;

        float sx = 640.0f + x1 * cam.zoom;
        float sy_screen = 360.0f + y2 * cam.zoom;

        //color by speed ( cool blue -> bright warm white)
        float speed2 = ps.vx[i]*ps.vx[i] + ps.vy[i]*ps.vy[i] + ps.vz[i]*ps.vz[i];
        float t=std::min(speed2 * 1.5f , 1.0f);
        auto r = static_cast<unsigned char>(70.0f + 185.0f * t);
        auto g = static_cast<unsigned char>(120.0f + 100.0f *t);
        auto b = static_cast<unsigned char>(255.0f - 85.0f *t);
        rlColor4ub(r,g,b,90);

        rlVertex2f(sx,sy_screen);
        rlVertex2f(sx,sy_screen +size);
        rlVertex2f(sx + size , sy_screen + size);
        rlVertex2f(sx + size , sy_screen);
    }
    rlEnd();
    rlSetTexture(0);
    EndBlendMode();

}

void updateCamera(ViewCamera &cam) {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 delta = GetMouseDelta();
        cam.yaw += delta.x * 0.005f;
        cam.pitch = std::clamp(cam.pitch + delta.y * 0.005f,-1.57f,1.57f);
    }
    float wheel = GetMouseWheelMove();
    if ( wheel != 0.0f) {
        cam.zoom=std::clamp(cam.zoom * (1.0f + wheel * 0.1f) , 10.0f , 1000.0f);
    }
}
