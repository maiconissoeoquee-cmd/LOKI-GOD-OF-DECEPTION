#include <jni.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <initializer_list>
#include <mutex>
#include <cstddef>
#include <vector>
#include <cstdint>
#define CGLTF_IMPLEMENTATION
#include "third_party/cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb_image.h"

namespace {
struct Vertex { float p[3], n[3], c[3], uv[2]; };
GLuint program = 0, worldVao = 0, worldVbo = 0, playerVao = 0, playerVbo = 0;
GLuint daggerVao = 0, daggerVbo = 0, daggerTexture = 0;
GLsizei daggerVertexCount = 0;
GLint uMvp = -1, uLight = -1, uUseTexture = -1, uAlbedo = -1;
std::vector<Vertex> worldMesh;
std::vector<Vertex> playerMesh;
std::vector<Vertex> daggerMesh;
int viewportWidth = 1, viewportHeight = 1;
float aspectRatio = 1.0f;

float playerX = 0.0f, playerZ = 6.2f, playerY = 0.0f;
float velocityX = 0.0f, velocityZ = 0.0f, velocityY = 0.0f;
float moveX = 0.0f, moveY = 0.0f;
std::atomic<float> requestedMoveX{0.0f}, requestedMoveY{0.0f};
std::atomic<bool> requestedRunning{false}, requestedCrouching{false}, requestedClimbing{false};
std::atomic<int> requestedAttacks{0}, requestedJumps{0}, requestedEquipToggles{0};
std::mutex lookInputMutex;
float pendingLookX = 0.0f, pendingLookY = 0.0f;
float cameraYaw = 0.0f, cameraPitch = 0.28f, playerYaw = 0.0f;
float previousTime = -1.0f, elapsedTime = 0.0f;
float attackTimer = 0.0f, lastAttackTime = -10.0f;
int comboStage = 0;
bool running = false, crouching = false, climbHeld = false, climbing = false;
bool grounded = true;
bool daggerEquipped = false;
bool daggerBufferAtHand = false;

const char* vertexShaderSource = R"(#version 300 es
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 aColor;
layout(location=3) in vec2 aUv;
uniform mat4 uMvp;
uniform vec3 uLight;
out vec3 vColor;
out vec2 vUv;
out float vLight;
void main() {
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vec3 normal = normalize(aNormal);
    vLight = 0.40 + 0.60 * max(dot(normal, normalize(uLight)), 0.0);
    vColor = aColor;
    vUv = aUv;
})";

const char* fragmentShaderSource = R"(#version 300 es
precision highp float;
in vec3 vColor;
in vec2 vUv;
in float vLight;
uniform sampler2D uAlbedo;
uniform int uUseTexture;
out vec4 fragColor;
void main() {
    vec4 baseColor = vec4(vColor, 1.0);
    if (uUseTexture == 1) baseColor *= texture(uAlbedo, vUv);
    fragColor = vec4(baseColor.rgb * vLight, baseColor.a);
})";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[2048] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        __android_log_print(ANDROID_LOG_ERROR, "LokiEngine", "shader compile: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void addTriangle(std::vector<Vertex>& target, const float* a, const float* b,
                 const float* c, const float* color) {
    const float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
    const float vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    const float length = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (length < 1.0e-6f) return;
    nx /= length; ny /= length; nz /= length;
    for (const float* point : {a, b, c}) {
        Vertex v{};
        for (int k = 0; k < 3; ++k) {
            v.p[k] = point[k];
            v.c[k] = color[k];
        }
        v.n[0] = nx; v.n[1] = ny; v.n[2] = nz;
        v.uv[0] = 0.0f; v.uv[1] = 0.0f;
        target.push_back(v);
    }
}

void addBox(std::vector<Vertex>& target, float x, float y, float z,
            float sx, float sy, float sz, const float* color,
            float yaw = 0.0f, float pitch = 0.0f, float roll = 0.0f) {
    const float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    const float local[8][3] = {
        {-hx,-hy,-hz},{hx,-hy,-hz},{hx,hy,-hz},{-hx,hy,-hz},
        {-hx,-hy,hz},{hx,-hy,hz},{hx,hy,hz},{-hx,hy,hz}
    };
    float p[8][3]{};
    const float cy = std::cos(yaw), syaw = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float cr = std::cos(roll), sr = std::sin(roll);
    for (int i = 0; i < 8; ++i) {
        float px = local[i][0], py = local[i][1], pz = local[i][2];
        const float py1 = py * cp - pz * sp;
        const float pz1 = py * sp + pz * cp;
        const float px2 = px * cr - py1 * sr;
        const float py2 = px * sr + py1 * cr;
        p[i][0] = x + px2 * cy + pz1 * syaw;
        p[i][1] = y + py2;
        p[i][2] = z - px2 * syaw + pz1 * cy;
    }
    // Each face is wound outwards; this fixes the original scene's back-face culling.
    const int faces[6][4] = {
        {0,3,2,1}, {4,5,6,7}, {0,4,7,3},
        {1,2,6,5}, {3,7,6,2}, {0,1,5,4}
    };
    for (const auto& face : faces) {
        addTriangle(target, p[face[0]], p[face[1]], p[face[2]], color);
        addTriangle(target, p[face[0]], p[face[2]], p[face[3]], color);
    }
}

void buildWorld() {
    worldMesh.clear();
    const float floor[] = {0.13f, 0.145f, 0.16f};
    const float stone[] = {0.24f, 0.255f, 0.27f};
    const float edge[] = {0.39f, 0.40f, 0.38f};
    const float dark[] = {0.075f, 0.09f, 0.105f};
    const float green[] = {0.075f, 0.48f, 0.25f};
    const float gold[] = {0.55f, 0.38f, 0.13f};

    addBox(worldMesh, 0, -0.22f, 0, 30, 0.35f, 30, floor);
    addBox(worldMesh, 0, -0.015f, 0, 7.8f, 0.16f, 7.8f, stone);
    addBox(worldMesh, 0, 0.08f, 0, 6.6f, 0.08f, 6.6f, edge);
    addBox(worldMesh, 0, 0.14f, 0, 5.9f, 0.05f, 5.9f, dark);

    for (int x : {-1, 1}) {
        for (int z : {-1, 1}) {
            const float px = static_cast<float>(x) * 7.2f;
            const float pz = static_cast<float>(z) * 7.2f;
            addBox(worldMesh, px, 1.7f, pz, 1.15f, 3.8f, 1.15f, stone);
            addBox(worldMesh, px, 3.55f, pz, 1.55f, 0.32f, 1.55f, edge);
            addBox(worldMesh, px, 1.15f, pz, 1.20f, 0.16f, 1.20f, green);
            addBox(worldMesh, px, 0.42f, pz, 1.35f, 0.12f, 1.35f, gold);
        }
    }

    addBox(worldMesh, 0, 2.0f, -10.0f, 19.0f, 4.3f, 0.75f, dark);
    addBox(worldMesh, 0, 4.25f, -10.0f, 20.0f, 0.38f, 1.05f, stone);
    for (int x : {-1, 1}) {
        addBox(worldMesh, static_cast<float>(x) * 9.0f, 1.35f, 0,
               0.65f, 2.8f, 12.0f, stone);
        addBox(worldMesh, static_cast<float>(x) * 9.0f, 2.8f, 0,
               0.9f, 0.18f, 12.0f, edge);
    }

    addBox(worldMesh, -3.1f, 2.2f, -9.45f, 0.55f, 4.4f, 0.65f, edge);
    addBox(worldMesh,  3.1f, 2.2f, -9.45f, 0.55f, 4.4f, 0.65f, edge);
    addBox(worldMesh, 0, 4.35f, -9.45f, 6.7f, 0.55f, 0.75f, edge);
    addBox(worldMesh, -3.1f, 2.2f, -9.05f, 0.12f, 3.7f, 0.10f, green);
    addBox(worldMesh,  3.1f, 2.2f, -9.05f, 0.12f, 3.7f, 0.10f, green);
    addBox(worldMesh, 0, 4.25f, -9.05f, 5.9f, 0.12f, 0.10f, green);

    // Low stone borders, floor inlays and a small altar give the courtyard readable scale.
    for (int i = -2; i <= 2; i += 2) {
        addBox(worldMesh, static_cast<float>(i) * 2.5f, 0.42f, 5.4f,
               2.0f, 0.85f, 0.85f, stone);
    }
    for (int x : {-1, 1}) {
        addBox(worldMesh, static_cast<float>(x) * 2.2f, -0.015f, -2.0f,
               0.10f, 0.035f, 8.5f, green);
    }
    addBox(worldMesh, 0, 0.62f, -4.8f, 2.3f, 1.15f, 1.2f, dark);
    addBox(worldMesh, 0, 1.22f, -4.8f, 1.9f, 0.12f, 1.0f, gold);
}

float groundAt(float x, float z);

void buildPlayer() {
    playerMesh.clear();
    const float armor[] = {0.12f, 0.19f, 0.16f};
    const float green[] = {0.12f, 0.43f, 0.25f};
    const float dark[] = {0.055f, 0.065f, 0.075f};
    const float gold[] = {0.72f, 0.49f, 0.16f};
    const float skin[] = {0.48f, 0.34f, 0.25f};

    const float bob = grounded && !crouching && (std::fabs(moveX) + std::fabs(moveY) > 0.08f)
        ? 0.035f * std::sin(elapsedTime * (running ? 15.0f : 10.0f)) : 0.0f;
    const float feet = playerY + bob;
    const float stance = crouching ? 0.72f : 1.0f;
    const float legSwing = climbing ? -0.18f : 0.48f * std::sin(elapsedTime * 10.5f) *
        std::min(1.0f, std::fabs(moveX) + std::fabs(moveY));
    const float armSwing = -legSwing * 0.75f;
    const float attack = attackTimer > 0.0f ? (0.95f + 0.45f * std::sin((0.34f - attackTimer) * 13.0f)) : 0.0f;
    const float leftPunch = (comboStage % 2 == 1) ? attack : 0.0f;
    const float rightPunch = (comboStage % 2 == 0) ? attack : 0.0f;

    // The figure is intentionally a temporary gameplay proxy, not the final Loki asset.
    addBox(playerMesh, playerX, feet + 0.13f, playerZ, 0.42f, 0.25f, 0.54f, dark, playerYaw);
    addBox(playerMesh, playerX, feet + 0.57f * stance, playerZ, 0.62f, 0.78f * stance, 0.34f,
           green, playerYaw);
    addBox(playerMesh, playerX, feet + 0.63f * stance, playerZ - 0.19f, 0.45f, 0.48f * stance,
           0.08f, armor, playerYaw);
    addBox(playerMesh, playerX, feet + 0.25f, playerZ - 0.02f, 0.68f, 0.13f, 0.40f,
           gold, playerYaw);

    addBox(playerMesh, playerX - 0.19f, feet + 0.16f, playerZ,
           0.24f, 0.42f, 0.28f, armor, playerYaw, legSwing);
    addBox(playerMesh, playerX + 0.19f, feet + 0.16f, playerZ,
           0.24f, 0.42f, 0.28f, armor, playerYaw, -legSwing);
    addBox(playerMesh, playerX - 0.19f, feet + 0.045f, playerZ - 0.04f,
           0.29f, 0.12f, 0.43f, dark, playerYaw);
    addBox(playerMesh, playerX + 0.19f, feet + 0.045f, playerZ - 0.04f,
           0.29f, 0.12f, 0.43f, dark, playerYaw);

    addBox(playerMesh, playerX - 0.43f, feet + 0.62f * stance, playerZ,
           0.23f, 0.62f * stance, 0.25f, armor, playerYaw, armSwing);
    addBox(playerMesh, playerX + 0.43f, feet + 0.62f * stance, playerZ,
           0.23f, 0.62f * stance, 0.25f, armor, playerYaw, -armSwing);
    addBox(playerMesh, playerX - 0.45f, feet + 0.31f * stance, playerZ - 0.05f,
           0.24f, 0.20f, 0.24f, gold, playerYaw);
    addBox(playerMesh, playerX + 0.45f, feet + 0.31f * stance, playerZ - 0.05f,
           0.24f, 0.20f, 0.24f, gold, playerYaw);

    // Punch poses extend one forearm toward the camera-facing direction.
    addBox(playerMesh, playerX - 0.44f, feet + 0.32f * stance,
           playerZ - 0.27f - leftPunch * 0.36f, 0.19f, 0.18f, 0.34f,
           skin, playerYaw, 0.0f, -leftPunch * 0.20f);
    addBox(playerMesh, playerX + 0.44f, feet + 0.32f * stance,
           playerZ - 0.27f - rightPunch * 0.36f, 0.19f, 0.18f, 0.34f,
           skin, playerYaw, 0.0f, rightPunch * 0.20f);

    const float headY = feet + (crouching ? 1.18f : 1.48f);
    addBox(playerMesh, playerX, headY, playerZ, 0.40f, 0.45f, 0.38f, skin, playerYaw);
    addBox(playerMesh, playerX, headY + 0.25f, playerZ, 0.48f, 0.12f, 0.44f, gold, playerYaw);
    addBox(playerMesh, playerX - 0.26f, headY + 0.43f, playerZ + 0.02f,
           0.12f, 0.46f, 0.12f, gold, playerYaw, 0.0f, -0.36f);
    addBox(playerMesh, playerX + 0.26f, headY + 0.43f, playerZ + 0.02f,
           0.12f, 0.46f, 0.12f, gold, playerYaw, 0.0f, 0.36f);

    // Short cloak behind the shoulders.
    addBox(playerMesh, playerX, feet + 0.60f * stance, playerZ + 0.27f,
           0.74f, 0.78f * stance, 0.10f, dark, playerYaw, 0.0f, 0.05f);
}

float groundAt(float x, float z) {
    if (std::fabs(x) < 2.9f && std::fabs(z) < 2.9f) return 0.165f;
    return 0.0f;
}

bool overlapsBox(float x, float z, float cx, float cz, float hx, float hz, float radius) {
    const float closestX = std::max(cx - hx, std::min(x, cx + hx));
    const float closestZ = std::max(cz - hz, std::min(z, cz + hz));
    const float dx = x - closestX, dz = z - closestZ;
    return dx * dx + dz * dz < radius * radius;
}

bool blocked(float x, float z) {
    const float r = 0.34f;
    if (x < -8.25f || x > 8.25f || z < -8.45f || z > 12.8f) return true;
    for (int sx : {-1, 1}) {
        for (int sz : {-1, 1}) {
            if (overlapsBox(x, z, static_cast<float>(sx) * 7.2f,
                            static_cast<float>(sz) * 7.2f, 0.72f, 0.72f, r)) return true;
        }
    }
    if (overlapsBox(x, z, -9.0f, 0.0f, 0.55f, 6.0f, r)) return true;
    if (overlapsBox(x, z,  9.0f, 0.0f, 0.55f, 6.0f, r)) return true;
    if (overlapsBox(x, z, 0.0f, -10.0f, 9.5f, 0.48f, r)) return true;
    return false;
}

bool nearClimbSurface() {
    const bool backWall = playerZ < -7.95f && std::fabs(playerX) < 8.1f;
    const bool sideWall = (playerX < -7.8f || playerX > 7.8f) && std::fabs(playerZ) < 5.5f;
    return backWall || sideWall;
}

void updateGame(float dt) {
    if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / 60.0f;
    elapsedTime += dt;
    attackTimer = std::max(0.0f, attackTimer - dt);

    {
        std::lock_guard<std::mutex> lock(lookInputMutex);
        cameraYaw -= pendingLookX * 5.2f;
        cameraPitch = std::max(-0.12f, std::min(0.72f, cameraPitch + pendingLookY * 2.8f));
        pendingLookX = 0.0f;
        pendingLookY = 0.0f;
    }
    moveX = requestedMoveX.load(std::memory_order_relaxed);
    moveY = requestedMoveY.load(std::memory_order_relaxed);
    running = requestedRunning.load(std::memory_order_relaxed);
    crouching = requestedCrouching.load(std::memory_order_relaxed);
    climbHeld = requestedClimbing.load(std::memory_order_relaxed);
    const int equipToggles = requestedEquipToggles.exchange(0, std::memory_order_relaxed);
    for (int i = 0; i < equipToggles; ++i) daggerEquipped = !daggerEquipped;

    const int attacks = requestedAttacks.exchange(0, std::memory_order_relaxed);
    for (int i = 0; i < attacks; ++i) {
        comboStage = (elapsedTime - lastAttackTime < 0.72f) ? (comboStage % 3) + 1 : 1;
        lastAttackTime = elapsedTime;
        attackTimer = 0.34f;
    }
    if (requestedJumps.exchange(0, std::memory_order_relaxed) > 0 && grounded && !climbing) {
        velocityY = 5.3f;
        grounded = false;
    }

    const float inputLength = std::sqrt(moveX * moveX + moveY * moveY);
    const float normX = inputLength > 1.0f ? moveX / inputLength : moveX;
    const float normY = inputLength > 1.0f ? moveY / inputLength : moveY;
    const float speed = crouching ? 1.25f : (running ? 5.1f : 3.15f);
    const float forwardX = std::sin(cameraYaw);
    const float forwardZ = -std::cos(cameraYaw);
    const float rightX = std::cos(cameraYaw);
    const float rightZ = std::sin(cameraYaw);
    float desiredX = (rightX * normX + forwardX * normY) * speed;
    float desiredZ = (rightZ * normX + forwardZ * normY) * speed;
    const float acceleration = grounded ? 13.0f : 5.0f;
    velocityX += (desiredX - velocityX) * std::min(1.0f, acceleration * dt);
    velocityZ += (desiredZ - velocityZ) * std::min(1.0f, acceleration * dt);

    const float nextX = playerX + velocityX * dt;
    if (!blocked(nextX, playerZ)) playerX = nextX;
    else velocityX = 0.0f;
    const float nextZ = playerZ + velocityZ * dt;
    if (!blocked(playerX, nextZ)) playerZ = nextZ;
    else velocityZ = 0.0f;

    climbing = climbHeld && nearClimbSurface() && playerY < 3.4f;
    if (climbing) {
        playerY = std::max(0.0f, std::min(3.4f, playerY + normY * 2.25f * dt));
        velocityY = 0.0f;
        grounded = false;
    } else {
        const float floorY = groundAt(playerX, playerZ);
        if (grounded && playerY < floorY) playerY = floorY;
        if (!grounded || playerY > floorY + 0.01f) {
            grounded = false;
            velocityY -= 15.5f * dt;
            playerY += velocityY * dt;
        }
        if (playerY <= floorY) {
            playerY = floorY;
            velocityY = 0.0f;
            grounded = true;
        }
    }

    if (inputLength > 0.12f && !climbing) {
        playerYaw = std::atan2(desiredX, -desiredZ);
    }
    if (playerY <= 0.0f && !climbing) grounded = true;
}

void perspective(float* m, float fovy, float aspect, float nearPlane, float farPlane) {
    const float t = 1.0f / std::tan(fovy * 0.5f);
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = t / aspect; m[5] = t;
    m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
    m[11] = -1.0f;
    m[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
}

void lookAt(float* m, const float* eye, const float* center, const float* up) {
    float f[3] = {center[0]-eye[0], center[1]-eye[1], center[2]-eye[2]};
    float len = std::sqrt(f[0]*f[0] + f[1]*f[1] + f[2]*f[2]);
    for (float& v : f) v /= len;
    float s[3] = {f[1]*up[2]-f[2]*up[1], f[2]*up[0]-f[0]*up[2], f[0]*up[1]-f[1]*up[0]};
    len = std::sqrt(s[0]*s[0] + s[1]*s[1] + s[2]*s[2]);
    for (float& v : s) v /= len;
    float u[3] = {s[1]*f[2]-s[2]*f[1], s[2]*f[0]-s[0]*f[2], s[0]*f[1]-s[1]*f[0]};
    float a[16] = {s[0],u[0],-f[0],0, s[1],u[1],-f[1],0, s[2],u[2],-f[2],0, 0,0,0,1};
    a[12] = -(s[0]*eye[0] + s[1]*eye[1] + s[2]*eye[2]);
    a[13] = -(u[0]*eye[0] + u[1]*eye[1] + u[2]*eye[2]);
    a[14] = f[0]*eye[0] + f[1]*eye[1] + f[2]*eye[2];
    for (int i = 0; i < 16; ++i) m[i] = a[i];
}

void multiply(float* out, const float* a, const float* b) {
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out[col*4+row] = 0.0f;
            for (int k = 0; k < 4; ++k) out[col*4+row] += a[k*4+row] * b[col*4+k];
        }
    }
}

void configureVertexArray(GLuint& vao, GLuint& vbo, const std::vector<Vertex>& data, GLenum usage) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(Vertex)),
                 data.data(), usage);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, p)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, n)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, c)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glBindVertexArray(0);
}


bool loadDaggerAsset(AAssetManager* manager) {
    if (!manager) return false;
    AAsset* asset = AAssetManager_open(manager, "models/elven-dagger.glb", AASSET_MODE_BUFFER);
    if (!asset) {
        __android_log_print(ANDROID_LOG_WARN, "LokiEngine", "models/elven-dagger.glb not found");
        return false;
    }
    const off_t length = AAsset_getLength(asset);
    if (length <= 0 || length > 32 * 1024 * 1024) {
        AAsset_close(asset);
        return false;
    }
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    const int readBytes = AAsset_read(asset, bytes.data(), bytes.size());
    AAsset_close(asset);
    if (readBytes != length) return false;

    cgltf_options options{};
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes.data(), bytes.size(), &data);
    if (result != cgltf_result_success || !data) {
        __android_log_print(ANDROID_LOG_ERROR, "LokiEngine", "cgltf_parse failed: %d", static_cast<int>(result));
        if (data) cgltf_free(data);
        return false;
    }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success) {
        __android_log_print(ANDROID_LOG_ERROR, "LokiEngine", "cgltf_load_buffers failed: %d", static_cast<int>(result));
        cgltf_free(data);
        return false;
    }

    daggerMesh.clear();
    bool textureLoaded = false;
    for (cgltf_size nodeIndex = 0; nodeIndex < data->nodes_count; ++nodeIndex) {
        const cgltf_node* node = &data->nodes[nodeIndex];
        if (!node->mesh) continue;
        cgltf_float nodeMatrix[16];
        cgltf_node_transform_world(node, nodeMatrix);

        for (cgltf_size primitiveIndex = 0; primitiveIndex < node->mesh->primitives_count; ++primitiveIndex) {
            const cgltf_primitive* primitive = &node->mesh->primitives[primitiveIndex];
            if (primitive->type != cgltf_primitive_type_triangles) continue;
            const cgltf_accessor* pos = nullptr;
            const cgltf_accessor* normal = nullptr;
            const cgltf_accessor* uv = nullptr;
            for (cgltf_size attributeIndex = 0; attributeIndex < primitive->attributes_count; ++attributeIndex) {
                const cgltf_attribute* attribute = &primitive->attributes[attributeIndex];
                if (attribute->type == cgltf_attribute_type_position && attribute->index == 0) pos = attribute->data;
                else if (attribute->type == cgltf_attribute_type_normal && attribute->index == 0) normal = attribute->data;
                else if (attribute->type == cgltf_attribute_type_texcoord && attribute->index == 0) uv = attribute->data;
            }
            if (!pos || !normal) continue;

            const cgltf_size vertexCount = pos->count;
            std::vector<float> positions(vertexCount * 3);
            std::vector<float> normals(vertexCount * 3);
            std::vector<float> texcoords(vertexCount * 2, 0.0f);
            if (cgltf_accessor_unpack_floats(pos, positions.data(), positions.size()) != positions.size() ||
                cgltf_accessor_unpack_floats(normal, normals.data(), normals.size()) != normals.size()) continue;
            if (uv) cgltf_accessor_unpack_floats(uv, texcoords.data(), texcoords.size());

            std::vector<uint32_t> indices;
            if (primitive->indices) {
                indices.resize(primitive->indices->count);
                if (cgltf_accessor_unpack_indices(primitive->indices, indices.data(),
                        sizeof(uint32_t), indices.size()) != indices.size()) continue;
            } else {
                indices.resize(vertexCount);
                for (cgltf_size i = 0; i < vertexCount; ++i) indices[i] = static_cast<uint32_t>(i);
            }

            float tint[4] = {0.78f, 0.72f, 0.55f, 1.0f};
            if (primitive->material && primitive->material->has_pbr_metallic_roughness) {
                for (int k = 0; k < 4; ++k)
                    tint[k] = primitive->material->pbr_metallic_roughness.base_color_factor[k];
            }

            for (cgltf_size triangle = 0; triangle + 2 < indices.size(); triangle += 3) {
                for (int corner = 0; corner < 3; ++corner) {
                    const uint32_t index = indices[triangle + corner];
                    if (index >= vertexCount) continue;
                    const float x = positions[index * 3 + 0];
                    const float y = positions[index * 3 + 1];
                    const float z = positions[index * 3 + 2];
                    const float wx = nodeMatrix[0]*x + nodeMatrix[4]*y + nodeMatrix[8]*z + nodeMatrix[12];
                    const float wy = nodeMatrix[1]*x + nodeMatrix[5]*y + nodeMatrix[9]*z + nodeMatrix[13];
                    const float wz = nodeMatrix[2]*x + nodeMatrix[6]*y + nodeMatrix[10]*z + nodeMatrix[14];
                    const float nx = normals[index * 3 + 0];
                    const float ny = normals[index * 3 + 1];
                    const float nz = normals[index * 3 + 2];
                    float outNx = nodeMatrix[0]*nx + nodeMatrix[4]*ny + nodeMatrix[8]*nz;
                    float outNy = -(nodeMatrix[2]*nx + nodeMatrix[6]*ny + nodeMatrix[10]*nz);
                    float outNz = nodeMatrix[1]*nx + nodeMatrix[5]*ny + nodeMatrix[9]*nz;
                    const float nl = std::sqrt(outNx*outNx + outNy*outNy + outNz*outNz);
                    if (nl > 1.0e-6f) { outNx /= nl; outNy /= nl; outNz /= nl; }

                    Vertex v{};
                    v.p[0] = wx;
                    v.p[1] = 1.48f - wz;
                    v.p[2] = -4.8f + wy;
                    v.n[0] = outNx; v.n[1] = outNy; v.n[2] = outNz;
                    v.c[0] = tint[0]; v.c[1] = tint[1]; v.c[2] = tint[2];
                    v.uv[0] = texcoords[index * 2 + 0];
                    v.uv[1] = texcoords[index * 2 + 1];
                    daggerMesh.push_back(v);
                }
            }

            if (!textureLoaded && primitive->material &&
                primitive->material->pbr_metallic_roughness.base_color_texture.texture) {
                cgltf_image* image = primitive->material->pbr_metallic_roughness.base_color_texture.texture->image;
                if (image && image->buffer_view && image->buffer_view->buffer &&
                    image->buffer_view->buffer->data) {
                    const cgltf_buffer_view* view = image->buffer_view;
                    const unsigned char* imageBytes = view->data
                        ? static_cast<const unsigned char*>(view->data)
                        : static_cast<const unsigned char*>(view->buffer->data) + view->offset;
                    int width = 0, height = 0, channels = 0;
                    stbi_set_flip_vertically_on_load(1);
                    stbi_uc* pixels = stbi_load_from_memory(imageBytes, static_cast<int>(view->size),
                                                            &width, &height, &channels, 4);
                    if (pixels && width > 0 && height > 0) {
                        glGenTextures(1, &daggerTexture);
                        glBindTexture(GL_TEXTURE_2D, daggerTexture);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                                     GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                        glGenerateMipmap(GL_TEXTURE_2D);
                        glBindTexture(GL_TEXTURE_2D, 0);
                        stbi_image_free(pixels);
                        textureLoaded = true;
                    } else {
                        __android_log_print(ANDROID_LOG_WARN, "LokiEngine", "Dagger texture decode failed: %s",
                                            stbi_failure_reason());
                    }
                }
            }
        }
    }

    cgltf_free(data);
    if (daggerMesh.empty()) {
        __android_log_print(ANDROID_LOG_ERROR, "LokiEngine", "No dagger triangle geometry found in GLB");
        return false;
    }
    configureVertexArray(daggerVao, daggerVbo, daggerMesh, GL_STATIC_DRAW);
    daggerVertexCount = static_cast<GLsizei>(daggerMesh.size());
    __android_log_print(ANDROID_LOG_INFO, "LokiEngine", "Dagger loaded: %d vertices; texture=%s",
                        daggerVertexCount, textureLoaded ? "yes" : "no");
    return true;
}

void initializeRenderer() {
    const GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    const GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    if (!vs || !fs) return;
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[2048] = {};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        __android_log_print(ANDROID_LOG_ERROR, "LokiEngine", "program link: %s", log);
        glDeleteProgram(program);
        program = 0;
        return;
    }
    uMvp = glGetUniformLocation(program, "uMvp");
    uLight = glGetUniformLocation(program, "uLight");
    uUseTexture = glGetUniformLocation(program, "uUseTexture");
    uAlbedo = glGetUniformLocation(program, "uAlbedo");
    buildWorld();
    playerMesh.clear();
    configureVertexArray(worldVao, worldVbo, worldMesh, GL_STATIC_DRAW);
    configureVertexArray(playerVao, playerVbo, playerMesh, GL_DYNAMIC_DRAW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}


void updateDaggerForEquipment() {
    if (daggerVertexCount <= 0 || daggerVbo == 0) return;
    if (!daggerEquipped && !daggerBufferAtHand) return;

    if (!daggerEquipped) {
        glBindBuffer(GL_ARRAY_BUFFER, daggerVbo);
        glBufferData(GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(daggerMesh.size() * sizeof(Vertex)),
            daggerMesh.data(), GL_DYNAMIC_DRAW);
        daggerBufferAtHand = false;
        return;
    }

    const float cy = std::cos(playerYaw), sy = std::sin(playerYaw);
    const float swing = attackTimer > 0.0f
        ? 0.65f * std::sin((0.34f - attackTimer) * 9.0f) : 0.0f;
    const float cs = std::cos(swing), ss = std::sin(swing);
    const float rightX = std::cos(playerYaw), rightZ = std::sin(playerYaw);
    const float forwardX = std::sin(playerYaw), forwardZ = -std::cos(playerYaw);
    const float handX = playerX + rightX * 0.42f + forwardX * 0.10f;
    const float handY = playerY + groundAt(playerX, playerZ) + (crouching ? 0.63f : 0.93f);
    const float handZ = playerZ + rightZ * 0.42f + forwardZ * 0.10f;
    const float scale = 0.62f;

    std::vector<Vertex> equipped;
    equipped.reserve(daggerMesh.size());
    for (const Vertex& source : daggerMesh) {
        const float lx = source.p[0] * scale;
        const float ly = (source.p[1] - 1.48f) * scale;
        const float lz = -(source.p[2] + 4.8f) * scale;

        const float rotatedY = ly * cs - lz * ss;
        const float rotatedZ = ly * ss + lz * cs;
        const float worldX = handX + lx * cy + rotatedZ * sy;
        const float worldY = handY + rotatedY;
        const float worldZ = handZ + lx * sy - rotatedZ * cy;

        float normalX = source.n[0];
        float normalY = source.n[1] * cs - source.n[2] * ss;
        float normalZ = source.n[1] * ss + source.n[2] * cs;
        const float worldNormalX = normalX * cy + normalZ * sy;
        const float worldNormalY = normalY;
        const float worldNormalZ = normalX * sy - normalZ * cy;

        Vertex v = source;
        v.p[0] = worldX; v.p[1] = worldY; v.p[2] = worldZ;
        v.n[0] = worldNormalX; v.n[1] = worldNormalY; v.n[2] = worldNormalZ;
        equipped.push_back(v);
    }

    glBindBuffer(GL_ARRAY_BUFFER, daggerVbo);
    glBufferData(GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(equipped.size() * sizeof(Vertex)),
        equipped.data(), GL_DYNAMIC_DRAW);
    daggerBufferAtHand = true;
}

void renderFrame(float time) {
    if (previousTime < 0.0f) previousTime = time;
    float dt = time - previousTime;
    previousTime = time;
    updateGame(dt);

    glViewport(0, 0, viewportWidth, viewportHeight);
    glClearColor(0.035f, 0.045f, 0.052f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!program || worldMesh.empty()) return;

    buildPlayer();
    glBindBuffer(GL_ARRAY_BUFFER, playerVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(playerMesh.size() * sizeof(Vertex)),
                 playerMesh.data(), GL_DYNAMIC_DRAW);

    const float playerHeight = playerY;
    const float cameraDistance = 5.4f;
    const float horizontal = std::cos(cameraPitch);
    const float eye[] = {
        playerX - std::sin(cameraYaw) * cameraDistance * horizontal,
        playerHeight + 2.25f + std::sin(cameraPitch) * cameraDistance,
        playerZ + std::cos(cameraYaw) * cameraDistance * horizontal
    };
    const float center[] = {
        playerX + std::sin(cameraYaw) * 1.1f,
        playerHeight + 1.05f,
        playerZ - std::cos(cameraYaw) * 1.1f
    };
    const float up[] = {0.0f, 1.0f, 0.0f};
    float projection[16], view[16], viewProjection[16];
    perspective(projection, 0.92f, aspectRatio, 0.08f, 85.0f);
    lookAt(view, eye, center, up);
    multiply(viewProjection, projection, view);

    updateDaggerForEquipment();

    glUseProgram(program);
    glUniformMatrix4fv(uMvp, 1, GL_FALSE, viewProjection);
    glUniform3f(uLight, -0.35f, 0.85f, 0.42f);
    glUniform1i(uAlbedo, 0);
    glUniform1i(uUseTexture, 0);
    glBindVertexArray(worldVao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(worldMesh.size()));
    glBindVertexArray(playerVao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(playerMesh.size()));
    if (daggerVertexCount > 0) {
        glUniform1i(uUseTexture, daggerTexture != 0 ? 1 : 0);
        if (daggerTexture != 0) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, daggerTexture); }
        glBindVertexArray(daggerVao);
        glDrawArrays(GL_TRIANGLES, 0, daggerVertexCount);
        glBindTexture(GL_TEXTURE_2D, 0);
        glUniform1i(uUseTexture, 0);
    }
    glBindVertexArray(0);
}

} // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeInit(JNIEnv* env, jclass, jobject javaAssetManager) {
    initializeRenderer();
    loadDaggerAsset(AAssetManager_fromJava(env, javaAssetManager));
}

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeResize(JNIEnv*, jclass, jint width, jint height) {
    viewportWidth = std::max(1, static_cast<int>(width));
    viewportHeight = std::max(1, static_cast<int>(height));
    aspectRatio = static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);
    glViewport(0, 0, viewportWidth, viewportHeight);
}

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeRender(JNIEnv*, jclass, jfloat time) {
    renderFrame(static_cast<float>(time));
}

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeTouch(JNIEnv*, jclass, jfloat dx, jfloat dy) {
    std::lock_guard<std::mutex> lock(lookInputMutex);
    pendingLookX += static_cast<float>(dx);
    pendingLookY += static_cast<float>(dy);
}

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeMove(JNIEnv*, jclass, jfloat x, jfloat y) {
    requestedMoveX.store(std::max(-1.0f, std::min(1.0f, static_cast<float>(x))), std::memory_order_relaxed);
    requestedMoveY.store(std::max(-1.0f, std::min(1.0f, static_cast<float>(y))), std::memory_order_relaxed);
}

extern "C" JNIEXPORT void JNICALL
Java_com_nexus_loki_GameActivity_nativeAction(JNIEnv*, jclass, jint action, jint pressed) {
    const bool down = pressed != 0;
    switch (action) {
        case 1: if (down) requestedAttacks.fetch_add(1, std::memory_order_relaxed); break;
        case 2: if (down) requestedJumps.fetch_add(1, std::memory_order_relaxed); break;
        case 3: requestedRunning.store(down, std::memory_order_relaxed); break;
        case 4: requestedCrouching.store(down, std::memory_order_relaxed); break;
        case 5: requestedClimbing.store(down, std::memory_order_relaxed); break;
        case 6: if (down) requestedEquipToggles.fetch_add(1, std::memory_order_relaxed); break;
        default: break;
    }
}
