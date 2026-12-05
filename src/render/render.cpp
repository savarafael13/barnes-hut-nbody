#include <raylib.h>
    #include "render/render.hpp"
    #include "sim/particle_system.hpp"
    #include <rlgl.h>
    #include <cmath>
    #include <algorithm>

    void projectPoint(float wx, float wy, float wz,
                      const ViewCamera& cam, float half_w, float half_h,
                      float& sx, float& sy)
    {
        const float cy = std::cos(cam.yaw),   sy_yaw = std::sin(cam.yaw);
        const float cp = std::cos(cam.pitch), sp     = std::sin(cam.pitch);

        // 3D rotation: yaw around Z, then pitch tilt around X
        float x1 = wx * cy - wy * sy_yaw;
        float y1 = wx * sy_yaw + wy * cy;
        float y2 = y1 * cp - wz * sp;

        sx = half_w + cam.pan_x + x1 * cam.zoom;
        sy = half_h + cam.pan_y + y2 * cam.zoom;
    }

    void drawParticles(const ParticleSystem& ps, const ViewCamera& cam) {
        std::size_t n = ps.pos_x.size();
        const float size = 1.5f;

        // Query current window center instead of hardcoding 640x360
        const float half_w = GetScreenWidth() * 0.5f;
        const float half_h = GetScreenHeight() * 0.5f;

        // Precompute camera trig once per frame (faster than calling projectPoint per particle)
        const float cy = std::cos(cam.yaw),   sy = std::sin(cam.yaw);
        const float cp = std::cos(cam.pitch), sp = std::sin(cam.pitch);

        BeginBlendMode(BLEND_ADDITIVE);
        rlSetTexture(rlGetTextureIdDefault());
        rlBegin(RL_QUADS);
        rlTexCoord2f(0.0f, 0.0f);

        for (std::size_t i = 0; i < n; i++) {
            rlCheckRenderBatchLimit(4);

            float x1 = ps.pos_x[i] * cy - ps.pos_y[i] * sy;
            float y1 = ps.pos_x[i] * sy + ps.pos_y[i] * cy;
            float y2 = y1 * cp - ps.pos_z[i] * sp;

            float sx        = half_w + cam.pan_x + x1 * cam.zoom;
            float sy_screen = half_h + cam.pan_y + y2 * cam.zoom;

            // Color by gravitational acceleration |a| instead of velocity:
            // acceleration is invariant to each galaxy's bulk drift speed, so both sides of a disk
            // stay symmetric (deep blue outer tidal arms -> fiery gold/orange cores).
            float a2 = ps.ax[i] * ps.ax[i] + ps.ay[i] * ps.ay[i] + ps.az[i] * ps.az[i];
            float a  = std::sqrt(a2);

            // Smoothly maps |a| from [0, inf) into [0, 1) without harsh clamping.
            // Lowering 1.2f shifts more of the arms toward gold; raising it keeps more blue.
            float t = a / (a + 1.2f);

            // 2-stage palette so the middle doesn't wash out to grey:
            //   t in [0.0, 0.5]: deep blue (30, 85, 255) -> bright cyan-white (110, 200, 255)
            //   t in [0.5, 1.0]: cyan-white (110, 200, 255) -> warm gold-orange (255, 165, 60)
            float rf, gf, bf;
            if (t < 0.5f) {
                float k = t * 2.0f;
                rf = 30.0f  + (110.0f - 30.0f)  * k;
                gf = 85.0f  + (200.0f - 85.0f)  * k;
                bf = 255.0f;
            } else {
                float k = (t - 0.5f) * 2.0f;
                rf = 110.0f + (255.0f - 110.0f) * k;
                gf = 200.0f + (165.0f - 200.0f) * k;
                bf = 255.0f + (60.0f  - 255.0f) * k;
            }

            auto r = static_cast<unsigned char>(rf);
            auto g = static_cast<unsigned char>(gf);
            auto b = static_cast<unsigned char>(bf);
            rlColor4ub(r, g, b, 65);


            rlVertex2f(sx,        sy_screen);
            rlVertex2f(sx,        sy_screen + size);
            rlVertex2f(sx + size, sy_screen + size);
            rlVertex2f(sx + size, sy_screen);
        }

        rlEnd();
        rlSetTexture(0);
        EndBlendMode();
    }

void updateCamera(ViewCamera& cam) {
        if (IsKeyPressed(KEY_A)) {
            cam.auto_orbit = !cam.auto_orbit;
        }
        if (cam.auto_orbit) {
            cam.yaw += 0.003f; // gentle rotation for 3D GIF capture
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 delta = GetMouseDelta();
            cam.yaw += delta.x * 0.005f;
            cam.pitch = std::clamp(cam.pitch + delta.y * 0.005f, -1.57f, 1.57f);
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            Vector2 delta = GetMouseDelta();
            cam.pan_x += delta.x;
            cam.pan_y += delta.y;
        }

        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            cam.zoom = std::clamp(cam.zoom * (1.0f + wheel * 0.1f), 10.0f, 1000.0f);
        }

        if (IsKeyPressed(KEY_C)) {
            cam.pan_x = 0.0f;
            cam.pan_y = 0.0f;
        }
    }

void drawHUD(std::size_t n, float theta, bool paused) {
        DrawFPS(16, 16);
        DrawText(TextFormat("Particles: %zu | theta: %.2f%s",
                            n, theta, paused ? " | PAUSED" : ""),
                 16, 42, 18, Color{200, 210, 230, 200});
        DrawText("Space: Pause | R: Reset | A: Orbit | H: Hide HUD | 1/2: Preset | Drag: Rotate | Scroll: Zoom",
                 16, GetScreenHeight() - 28, 16, Color{160, 170, 190, 180});
    }
