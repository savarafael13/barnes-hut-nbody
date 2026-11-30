#include <raylib.h>
#include <omp.h>

#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include "sim/integrator.hpp"

int main() {
    InitWindow(1280, 720, "Barnes-Hut N-Body");
    SetTargetFPS(60);

    //
    ParticleSystem ps(1024);
    ps.initialState(1024,1.0f,3.0f);


    while (!WindowShouldClose()) {
        step(ps,0.001f); //
        BeginDrawing();
        ClearBackground(BLACK);
        drawParticles(ps);

        DrawFPS(16, 16);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}