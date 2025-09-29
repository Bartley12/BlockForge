#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <bullet/btBulletDynamicsCommon.h>

#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>

namespace fs = std::filesystem;

// Simple block struct
struct Block {
    Vector3 pos;
    Vector3 size;
};

// Load map: each line "px py pz sx sy sz"
bool LoadMap(const std::string& path, std::vector<Block>& outBlocks) {
    std::ifstream in(path);
    if (!in.is_open()) return false;

    outBlocks.clear();
    float px, py, pz, sx, sy, sz;
    while (in >> px >> py >> pz >> sx >> sy >> sz) {
        outBlocks.push_back({ {px, py, pz}, {sx, sy, sz} });
    }
    return !outBlocks.empty();
}

int main() {
    // --- Init Window & Physics ---
    InitWindow(1024, 768, "BlockForgeStarter");
    SetTargetFPS(60);

    btDefaultCollisionConfiguration cfg;
    btCollisionDispatcher disp(&cfg);
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world(&disp, &broadphase, &solver, &cfg);
    world.setGravity(btVector3(0, -9.81f, 0));

    // --- Camera ---
    Camera3D cam{};
    cam.position = { 20, 20, 20 };
    cam.target = { 0,  0,  0 };
    cam.up = { 0,  1,  0 };
    cam.fovy = 45;
    cam.projection = CAMERA_PERSPECTIVE;

    // --- Discover .blockforge files ---
    std::vector<std::string> maps;
    for (auto& p : fs::directory_iterator(fs::current_path())) {
        if (p.path().extension() == ".blockforge")
            maps.push_back(p.path().string());
    }
    if (maps.empty()) {
        std::cerr << "No .blockforge files found in "
            << fs::current_path() << "\n";
        return 1;
    }

    int selected = 0;
    bool mapLoaded = false;
    std::vector<Block> blocks;

    // --- Main Loop ---
    while (!WindowShouldClose()) {
        // 1) File‐selector UI
        if (!mapLoaded) {
            if (IsKeyPressed(KEY_DOWN)) selected = (selected + 1) % maps.size();
            if (IsKeyPressed(KEY_UP))   selected = (selected - 1 + maps.size()) % maps.size();
            if (IsKeyPressed(KEY_ENTER)) {
                if (LoadMap(maps[selected], blocks)) {
                    // create static rigid bodies
                    for (auto& b : blocks) {
                        auto* shape = new btBoxShape(
                            btVector3(b.size.x / 2, b.size.y / 2, b.size.z / 2));
                        btTransform tf; tf.setIdentity();
                        tf.setOrigin(btVector3(b.pos.x, b.pos.y, b.pos.z));
                        auto* ms = new btDefaultMotionState(tf);
                        btRigidBody::btRigidBodyConstructionInfo ci(0.0f, ms, shape);
                        auto* rb = new btRigidBody(ci);
                        world.addRigidBody(rb);
                    }
                    mapLoaded = true;
                }
            }

            BeginDrawing();
            ClearBackground(DARKGRAY);
            DrawText("Select a .blockforge map:", 20, 20, 20, WHITE);
            for (int i = 0; i < (int)maps.size(); i++) {
                Color c = (i == selected) ? YELLOW : LIGHTGRAY;
                DrawText(maps[i].c_str(), 40, 60 + i * 24, 20, c);
            }
            EndDrawing();
            continue;
        }

        // 2) Physics + Rendering
        world.stepSimulation(GetFrameTime());
        BeginDrawing();
        ClearBackground(RAYWHITE);

        BeginMode3D(cam);
        for (auto& b : blocks) {
            DrawCubeV(b.pos, b.size, BLUE);
            DrawCubeWiresV(b.pos, b.size, BLACK);
        }
        EndMode3D();

        DrawText("Press ESC to quit", 10, 10, 20, GRAY);
        EndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) break;
    }

    CloseWindow();
    return 0;
}
