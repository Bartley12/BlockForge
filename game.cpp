#include "game.h"
#include <cstdio>
#include <cstring>

void Game::Run() {
    Init();
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Update(dt);
        Render();
    }
    Cleanup();
}

void Game::Init() {
    InitWindow(1280, 720, "Boblox - PS1 Warp (Player Only)");
    SetTargetFPS(60);
    InitAudioDevice();

    clickSound = LoadSound("click.wav");
    zoomSound = LoadSound("zoom.wav");
    jumpSound = LoadSound("jump.wav");

    Image cursorImg = LoadImage("cursor.png");
    cursorTex = LoadTextureFromImage(cursorImg);
    UnloadImage(cursorImg);

    camera.position = { 10, 10, 10 };
    camera.target = { 0, 0, 0 };
    camera.up = { 0, 5, 0 };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    ps1Shader = LoadShader("ps1_warp.vs", "ps1_warp.fs");
    timeLoc = GetShaderLocation(ps1Shader, "uTime");
    snapLoc = GetShaderLocation(ps1Shader, "uSnap");

    playerModel = LoadModel("player.obj");
    playerTex = LoadTexture("player.png");
    playerModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = playerTex;
    playerModel.materials[0].shader = ps1Shader;

    cfg = new btDefaultCollisionConfiguration();
    disp = new btCollisionDispatcher(cfg);
    broadphase = new btDbvtBroadphase();
    solver = new btSequentialImpulseConstraintSolver();
    dynamicsWorld = new btDiscreteDynamicsWorld(disp, broadphase, solver, cfg);
    dynamicsWorld->setGravity(btVector3(0, -50.0f, 0));

    auto* groundShape = new btBoxShape(btVector3(50, 1, 50));
    auto* groundMotion = new btDefaultMotionState(
        btTransform(btQuaternion(0, 0, 0, 1), btVector3(0, -1, 0))
    );
    btRigidBody::btRigidBodyConstructionInfo groundCI(0.0f, groundMotion, groundShape);
    btRigidBody* groundBody = new btRigidBody(groundCI);
    dynamicsWorld->addRigidBody(groundBody);

    auto* playerShape = new btBoxShape(btVector3(1, 2, 1));
    btTransform playerTrans;
    playerTrans.setIdentity();
    playerTrans.setOrigin(btVector3(0, 5, 0));
    auto* playerMotion = new btDefaultMotionState(playerTrans);
    btVector3 inertia(0, 0, 0);
    playerShape->calculateLocalInertia(1.0f, inertia);
    btRigidBody::btRigidBodyConstructionInfo playerCI(1.0f, playerMotion, playerShape, inertia);
    playerBody = new btRigidBody(playerCI);
    playerBody->setFriction(1.0f);
    playerBody->setAngularFactor(btVector3(0, 0, 0));
    playerBody->setDamping(0.5f, 0.0f);
    playerBody->setActivationState(DISABLE_DEACTIVATION);
    dynamicsWorld->addRigidBody(playerBody);

    // Load map.txt blocks
    FILE* file = fopen("map.txt", "r");
    if (file) {
        char line[256];
        int z = 0;
        while (fgets(line, sizeof(line), file)) {
            int len = (int)strlen(line);
            for (int x = 0; x < len; x++) {
                if (line[x] == '#') {
                    blockPositions.push_back(Vector3{ (float)x, 0.0f, (float)z });
                }
            }
            z++;
        }
        fclose(file);
    }
}

void Game::Update(float dt) {
    dynamicsWorld->stepSimulation(dt, 10);
    jumpCooldown -= dt;

    if (IsWindowFocused()) {
        if (!mouseLocked) {
            DisableCursor();
            SetMousePosition(GetScreenWidth() / 2, GetScreenHeight() / 2);
            mouseLocked = true;
        }
    }
    else {
        if (mouseLocked) {
            EnableCursor();
            mouseLocked = false;
        }
    }

    float time = GetTime();
    float snap = 1.0f / 240.0f;
    SetShaderValue(ps1Shader, timeLoc, &time, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ps1Shader, snapLoc, &snap, SHADER_UNIFORM_FLOAT);

    if (mouseLocked && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 md = GetMouseDelta();
        yaw -= md.x * 0.005f;
        pitch -= md.y * 0.005f;
        pitch = Clamp(pitch, -PI / 2 + 0.1f, PI / 2 - 0.05f);
        SetMousePosition(GetScreenWidth() / 2, GetScreenHeight() / 2);
    }

    float wheel = GetMouseWheelMove();
    if (wheel != 0) {
        distance = Clamp(distance - wheel * 1.5f, 2.0f, 50.0f);
        PlaySound(zoomSound);
    }

    btTransform transform;
    playerBody->getMotionState()->getWorldTransform(transform);
    btVector3 po = transform.getOrigin();
    Vector3 playerPos = { po.x(), po.y(), po.z() };
    btVector3 vel = playerBody->getLinearVelocity();

    bool isGrounded = (playerPos.y <= 2.01f && fabs(vel.getY()) < 1.0f);
    if (IsKeyPressed(KEY_SPACE) && isGrounded && jumpCooldown <= 0.0f) {
        vel.setY(25.0f);
        playerBody->setLinearVelocity(vel);
        PlaySound(jumpSound);
        jumpCooldown = 1.0f;
    }

    Vector2 inputDir = { 0, 0 };
    if (IsKeyDown(KEY_W)) inputDir.y += 1;
    if (IsKeyDown(KEY_S)) inputDir.y -= 1;
    if (IsKeyDown(KEY_D)) inputDir.x -= 1;
    if (IsKeyDown(KEY_A)) inputDir.x += 1;
    if (inputDir.x || inputDir.y) {
        Vector2 norm = Vector2Normalize(inputDir);
        Vector3 forward = { sinf(yaw), 0, cosf(yaw) };
        Vector3 right = { cosf(yaw), 0, -sinf(yaw) };
        Vector3 dir = Vector3Add(
            Vector3Scale(forward, norm.y),
            Vector3Scale(right, norm.x)
        );
        btVector3 force = -btVector3(dir.x, 0, dir.z) * 120.0f;
        playerBody->applyCentralForce(force);
        playerYaw = atan2f(-dir.x, -dir.z) * RAD2DEG;
    }

    float hsp = sqrtf(vel.getX() * vel.getX() + vel.getZ() * vel.getZ());
    if (hsp > 16.0f) {
        float s = 16.0f / hsp;
        vel.setX(vel.getX() * s);
        vel.setZ(vel.getZ() * s);
        playerBody->setLinearVelocity(vel);
    }

    Vector3 offset = {
        distance * cosf(pitch) * sinf(yaw),
        distance * sinf(pitch),
        distance * cosf(pitch) * cosf(yaw)
    };
    camera.position = Vector3Add(playerPos, offset);
    camera.target = playerPos;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) PlaySound(clickSound);
}

void Game::Render() {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    BeginMode3D(camera);

    btTransform transform;
    playerBody->getMotionState()->getWorldTransform(transform);
    btVector3 po = transform.getOrigin();
    Vector3 playerPos = { po.x(), po.y(), po.z() };

    DrawModelEx(playerModel, playerPos, { 0,1,0 }, playerYaw, Vector3One(), WHITE);

    for (const auto& pos : blockPositions) {
        DrawCube(pos, 1, 1, 1, DARKGRAY);
        DrawCubeWires(pos, 1, 1, 1, BLACK);
    }

    EndMode3D();
    DrawTexture(cursorTex, GetMouseX(), GetMouseY(), WHITE);
    EndDrawing();
}

void Game::Cleanup() {
    UnloadShader(ps1Shader);
    UnloadModel(playerModel);
    UnloadTexture(playerTex);
    UnloadTexture(cursorTex);
    UnloadSound(clickSound);
    UnloadSound(zoomSound);
    UnloadSound(jumpSound);
    CloseAudioDevice();
    CloseWindow();

    delete playerBody;
    delete dynamicsWorld;
    delete solver;
    delete broadphase;
    delete disp;
    delete cfg;
}
