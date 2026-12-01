#include <raylib.h>
#include <omp.h>

#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include "sim/integrator.hpp"
#include "sim/octree.hpp"

int main() {
    InitWindow(1280, 720, "Barnes-Hut N-Body");
    SetTargetFPS(60);

    //
    ParticleSystem ps(20000);
    Octree tree;
    ps.initialState(20000,1.0f,3.0f);
    tree.build(ps);
    tree.computeForce(ps,0.75f,1.0f,0.01f);

    while (!WindowShouldClose()) {
        step(ps,tree,0.001f);
        BeginDrawing();
        ClearBackground(BLACK);
        drawParticles(ps);

        DrawFPS(16, 16);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}