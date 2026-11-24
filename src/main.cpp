#include <raylib.h>
#include <omp.h>

#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include "sim/integrator.hpp"

int main() {
    InitWindow(1280, 720, "Barnes-Hut N-Body");
    SetTargetFPS(60);

    //
    ParticleSystem ps(512);
    ps.initialState(512,1.0f,3.0f);


    while (!WindowShouldClose()) {
        for (int k=0 ; k<4;++k) step(ps,0.001f); //
        BeginDrawing();
        drawParticles(ps);
        ClearBackground(BLACK);
        DrawFPS(16, 16);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}