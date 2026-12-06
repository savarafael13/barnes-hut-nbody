#include <raylib.h>
#include <omp.h>

#include "render/render.hpp"
#include "sim/particle_system.hpp"
#include "sim/integrator.hpp"
#include "sim/octree.hpp"
#include "sim/bench.hpp"
#include <string_view>

int main(int argc , char** argv) {

    if (argc > 1 && std::string_view(argv[1]) == "--bench") {
        return runBenchmark();
    }

    InitWindow(1000, 650, "Barnes-Hut N-Body");
    //SetTargetFPS(60);
    const std::size_t N = 12500;


    //
    ParticleSystem ps(N);
    Octree tree;


    ViewCamera cam;
    cam.zoom=110.0f;


    AppState app;

    resetSimulation(ps,tree,app.preset,app.theta);

    while (!WindowShouldClose()) {
        handleInput(app, ps, tree);
        if (!app.paused) step(ps, tree, app.dt, app.theta);
        updateCamera(cam);

        BeginDrawing();
        ClearBackground(BLACK);

        drawParticles(ps, cam);
        drawOctreeOverlay(tree, ps, cam, app.vis_mode, app.theta);
        if (app.show_hud) drawHUD(N, app.theta, app.paused);

        EndDrawing();
    }





    CloseWindow();
    return 0;
}