#include <raylib.h>
#include <omp.h>
//#include "sim/particle_system.hpp"


int main() {
    InitWindow(1280, 720, "Barnes-Hut N-Body");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        DrawFPS(16, 16);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}