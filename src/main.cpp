#include <raylib.h>
#include <omp.h>

#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include "sim/integrator.hpp"
#include "sim/octree.hpp"


int main() {
    InitWindow(1280, 720, "Barnes-Hut N-Body");
    SetTargetFPS(60);
    const std::size_t N = 15000;
    const float dt = 0.005;
    const float theta = 0.75f;

    //
    ParticleSystem ps(N);
    Octree tree;


    ViewCamera cam;
    cam.zoom=110.0f;

    int preset = 1;
    bool paused = false;
    bool show_hud = true;

    resetSimulation(ps,tree,preset,theta);

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
            if (IsKeyPressed(KEY_H))     show_hud = !show_hud;
            if (IsKeyPressed(KEY_R))     resetSimulation(ps, tree, preset, theta);
            if (IsKeyPressed(KEY_ONE))   resetSimulation(ps, tree, preset = 1, theta);
            if (IsKeyPressed(KEY_TWO))   resetSimulation(ps, tree, preset = 2, theta);

            if (!paused) step(ps, tree, dt, theta);
            updateCamera(cam);

            BeginDrawing();
            ClearBackground(BLACK);
            drawParticles(ps, cam);
            if (show_hud) drawHUD(N, theta, paused);
            EndDrawing();

    }

    CloseWindow();
    return 0;
}