#pragma once

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <bullet/btBulletDynamicsCommon.h>
#include <vector>

class Game {
public:
    void Run();

private:
    void Init();
    void Update(float dt);
    void Render();
    void Cleanup();

    Camera3D camera{};
    Shader ps1Shader{};
    int timeLoc = -1;
    int snapLoc = -1;

    Model playerModel{};
    Texture2D playerTex{};
    Texture2D cursorTex{};
    Sound clickSound{};
    Sound zoomSound{};
    Sound jumpSound{};

    btDefaultCollisionConfiguration* cfg = nullptr;
    btCollisionDispatcher* disp = nullptr;
    btBroadphaseInterface* broadphase = nullptr;
    btSequentialImpulseConstraintSolver* solver = nullptr;
    btDiscreteDynamicsWorld* dynamicsWorld = nullptr;

    btRigidBody* playerBody = nullptr;

    float yaw = 0.0f;
    float pitch = 0.0f;
    float distance = 10.0f;
    float playerYaw = 0.0f;
    float jumpCooldown = 0.0f;
    bool mouseLocked = false;

    std::vector<Vector3> blockPositions;

    static constexpr int GLSL_VERSION = 330;
};
