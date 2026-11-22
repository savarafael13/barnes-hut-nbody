#include <raylib.h>
#include <omp.h>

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