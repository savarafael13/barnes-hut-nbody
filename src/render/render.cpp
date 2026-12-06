#include <raylib.h>
    #include "render/render.hpp"
    #include "sim/particle_system.hpp"
    #include <rlgl.h>
    #include <cmath>
    #include <algorithm>
#include "sim/integrator.hpp"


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
        DrawText("Space: Pause | R: Reset | A: Orbit |O: Grid/Walk | H: Hide HUD | 1/2: Preset | Drag: Rotate | Scroll: Zoom",
                 16, GetScreenHeight() - 28, 16, Color{160, 170, 190, 180});
    }

 // Draws the 12 wireframe edges of an axis-aligned 3D cube inside an active rlBegin(RL_LINES) batch
    static void drawWireBox(float cx, float cy, float cz, float h,
                            const ViewCamera& cam, float half_w, float half_h,
                            unsigned char r, unsigned char g, unsigned char b, unsigned char a)
    {
        static constexpr int edges[12][2] = {
            {0,1}, {2,3}, {4,5}, {6,7}, // X edges
            {0,2}, {1,3}, {4,6}, {5,7}, // Y edges
            {0,4}, {1,5}, {2,6}, {3,7}  // Z edges
        };

        float sx[8], sy[8];
        for (int c = 0; c < 8; ++c) {
            float wx = cx + ((c & 1) ? h : -h);
            float wy = cy + ((c & 2) ? h : -h);
            float wz = cz + ((c & 4) ? h : -h);
            projectPoint(wx, wy, wz, cam, half_w, half_h, sx[c], sy[c]);
        }

        rlCheckRenderBatchLimit(24);
        rlColor4ub(r, g, b, a);
        for (int e = 0; e < 12; ++e) {
            rlVertex2f(sx[edges[e][0]], sy[edges[e][0]]);
            rlVertex2f(sx[edges[e][1]], sy[edges[e][1]]);
        }
    }

    struct WalkBox {
        int node_idx;
        float cx, cy, cz;
        int depth;
    };

// Option A: Draws octree subdivisions up to max_draw_depth so dense cores show finer boxes
    static void drawOctreeGrid(const Octree& tree, const ViewCamera& cam,
                               float half_w, float half_h, int max_draw_depth)
    {
        const auto& nodes = tree.getNodes();
        if (nodes.empty()) return;

        float rcx, rcy, rcz;
        tree.getRootCenter(rcx, rcy, rcz);

        WalkBox stack[512];
        int sp = 0;
        stack[sp++] = {0, rcx, rcy, rcz, 0};

        rlBegin(RL_LINES);
        while (sp > 0) {
            WalkBox cur = stack[--sp];
            const Node& node = nodes[cur.node_idx];
            if (node.body_idx == -1) continue;

            // Fade deeper boxes slightly so the root/mid structure stays readable
            auto alpha = static_cast<unsigned char>(std::max(20, 60 - cur.depth * 8));
            drawWireBox(cur.cx, cur.cy, cur.cz, node.half_size,
                        cam, half_w, half_h, 175, 190, 215, alpha);

            if (node.body_idx == -2 && cur.depth < max_draw_depth) {
                float ch = node.half_size * 0.5f;
                for (int oct = 0; oct < 8; ++oct) {
                    int child = node.children[oct];
                    if (child != -1 && sp < 512) {
                        stack[sp++] = {
                            child,
                            cur.cx + ((oct & 1)        ? ch : -ch),
                            cur.cy + (((oct >> 1) & 1) ? ch : -ch),
                            cur.cz + (((oct >> 2) & 1) ? ch : -ch),
                            cur.depth + 1
                        };
                    }
                }
            }
        }
        rlEnd();
    }

    // Option B: Picks one outer star and visualizes the exact Barnes-Hut walk for it:
    // green boxes = accepted cells (s/d < theta), yellow lines = force vectors to their COMs
    static void drawBarnesHutWalk(const Octree& tree, const ParticleSystem& ps,
                                    const ViewCamera& cam, float half_w, float half_h, float theta)
    {
        const auto& nodes = tree.getNodes();
        std::size_t n = ps.pos_x.size();
        if (nodes.empty() || n == 0) return;

        // Pick the particle closest to a fixed outer-arm spot (1.2, 0.8, 0.0)
        // so Morton sorting each frame doesn't make the highlighted star jump across the screen.
        int target_idx = 0;
        float best_d2 = 1e30f;
        for (std::size_t i = 0; i < n; ++i) {
            float dx = ps.pos_x[i] - 1.2f;
            float dy = ps.pos_y[i] - 0.8f;
            float dz = ps.pos_z[i];
            float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < best_d2) {
                best_d2 = d2;
                target_idx = static_cast<int>(i);
            }
        }

        const float px = ps.pos_x[target_idx];
        const float py = ps.pos_y[target_idx];
        const float pz = ps.pos_z[target_idx];
        const float theta2 = theta * theta;

        float psx, psy;
        projectPoint(px, py, pz, cam, half_w, half_h, psx, psy);

        float rcx, rcy, rcz;
        tree.getRootCenter(rcx, rcy, rcz);

        WalkBox stack[512];
        int sp = 0;
        stack[sp++] = {0, rcx, rcy, rcz, 0};

        rlBegin(RL_LINES);
        while (sp > 0) {
            WalkBox cur = stack[--sp];
            const Node& node = nodes[cur.node_idx];
            if (node.body_idx == -1 || node.body_idx == target_idx) continue;

            float dx = node.com_x - px;
            float dy = node.com_y - py;
            float dz = node.com_z - pz;
            float dist2 = dx * dx + dy * dy + dz * dz;

            bool is_leaf = (node.body_idx >= 0 || node.body_idx == -3);
            float s = 2.0f * node.half_size;

            if (is_leaf || (s * s < theta2 * dist2)) {
                // Accepted node: draw its box (skip tiny single-particle boxes so lines stay clear)
                if (!is_leaf) {
                    drawWireBox(cur.cx, cur.cy, cur.cz, node.half_size,
                                cam, half_w, half_h, 175, 190, 215, 90);
                }

                // Draw approximation line from target particle to this cell's center of mass
                float cx_s, cy_s;
                projectPoint(node.com_x, node.com_y, node.com_z, cam, half_w, half_h, cx_s, cy_s);
                rlCheckRenderBatchLimit(2);
                rlColor4ub(255, 60, 120, is_leaf ? 120 : 80);
                rlVertex2f(psx, psy);
                rlVertex2f(cx_s, cy_s);
            } else {
                // Node too close/big: open its children
                float ch = node.half_size * 0.5f;
                for (int oct = 0; oct < 8; ++oct) {
                    int child = node.children[oct];
                    if (child != -1 && sp < 512) {
                        stack[sp++] = {
                            child,
                            cur.cx + ((oct & 1)        ? ch : -ch),
                            cur.cy + (((oct >> 1) & 1) ? ch : -ch),
                            cur.cz + (((oct >> 2) & 1) ? ch : -ch),
                            cur.depth + 1
                        };
                    }
                }
            }
        }
        rlEnd();

        // Highlight the target star itself so the origin of all lines is obvious
        DrawCircleLines(static_cast<int>(psx), static_cast<int>(psy), 6.0f, WHITE);
        DrawCircle(static_cast<int>(psx), static_cast<int>(psy), 3.0f, Color{255,60,120,255});
    }

    void drawOctreeOverlay(const Octree& tree, const ParticleSystem& ps,
                           const ViewCamera& cam, int mode, float theta)
    {
        if (mode == 0) return;

        const float half_w = GetScreenWidth() * 0.5f;
        const float half_h = GetScreenHeight() * 0.5f;

        if (mode == 1 || mode == 3) {
            drawOctreeGrid(tree, cam, half_w, half_h, 5);
        }
        if (mode == 2 || mode == 3) {
            drawBarnesHutWalk(tree, ps, cam, half_w, half_h, theta);
        }
    }

void handleInput(AppState& app, ParticleSystem& ps, Octree& tree) {
        if (IsKeyPressed(KEY_SPACE)) app.paused = !app.paused;
        if (IsKeyPressed(KEY_H))     app.show_hud = !app.show_hud;
        if (IsKeyPressed(KEY_O))     app.vis_mode = (app.vis_mode + 1) % 4;
        if (IsKeyPressed(KEY_R))     resetSimulation(ps, tree, app.preset, app.theta);
        if (IsKeyPressed(KEY_ONE))   resetSimulation(ps, tree, app.preset = 1, app.theta);
        if (IsKeyPressed(KEY_TWO))   resetSimulation(ps, tree, app.preset = 2, app.theta);

        if (IsKeyPressed(KEY_UP))    app.theta = std::min(app.theta + 0.05f, 1.50f);
        if (IsKeyPressed(KEY_DOWN))  app.theta = std::max(app.theta - 0.05f, 0.15f);
    }
