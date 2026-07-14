#include "game_engine.h"
#include <stdlib.h>
#include <string.h>

// ==================== 数学库 ====================

Mat4 mat4_perspective(float fovY, float aspect, float nearZ, float farZ) {
    Mat4 result;
    float f = 1.0f / tanf(fovY * 0.5f);
    float nf = 1.0f / (nearZ - farZ);
    memset(result.m, 0, sizeof(result.m));
    result.m[0] = f / aspect;
    result.m[5] = f;
    result.m[10] = (farZ + nearZ) * nf;
    result.m[11] = -1.0f;
    result.m[14] = (2.0f * farZ * nearZ) * nf;
    return result;
}

Mat4 mat4_lookat(const Vec3& eye, const Vec3& center, const Vec3& up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    Mat4 result;
    result.m[0] = s.x;  result.m[4] = s.y;  result.m[8]  = s.z;  result.m[12] = -dot(s, eye);
    result.m[1] = u.x;  result.m[5] = u.y;  result.m[9]  = u.z;  result.m[13] = -dot(u, eye);
    result.m[2] = -f.x; result.m[6] = -f.y; result.m[10] = -f.z; result.m[14] = dot(f, eye);
    result.m[3] = 0;    result.m[7] = 0;    result.m[11] = 0;    result.m[15] = 1;
    return result;
}

Mat4 mat4_rotation_x(float angle) {
    Mat4 r;
    float c = cosf(angle), s = sinf(angle);
    r.m[5] = c;  r.m[6] = s;
    r.m[9] = -s; r.m[10] = c;
    return r;
}

Mat4 mat4_rotation_y(float angle) {
    Mat4 r;
    float c = cosf(angle), s = sinf(angle);
    r.m[0] = c;  r.m[2] = -s;
    r.m[8] = s;  r.m[10] = c;
    return r;
}

Mat4 mat4_rotation_z(float angle) {
    Mat4 r;
    float c = cosf(angle), s = sinf(angle);
    r.m[0] = c;  r.m[1] = s;
    r.m[4] = -s; r.m[5] = c;
    return r;
}

Mat4 mat4_translation(const Vec3& v) {
    Mat4 r;
    r.m[12] = v.x; r.m[13] = v.y; r.m[14] = v.z;
    return r;
}

Mat4 mat4_multiply(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            r.m[j*4 + i] = 0;
            for (int k = 0; k < 4; k++) {
                r.m[j*4 + i] += a.m[k*4 + i] * b.m[j*4 + k];
            }
        }
    }
    return r;
}

// ==================== 游戏引擎 ====================

static GameState g_state;
static CloudData g_clouds[MAX_CLOUDS];

// 柏林噪声简化版
static float noise2D(int x, int y) {
    int n = x + y * 57;
    n = (n << 13) ^ n;
    float v = (float)((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 2147483648.0f;
    return v;
}

static float smoothNoise2D(int x, int y) {
    float corners = (noise2D(x-1, y-1) + noise2D(x+1, y-1) + noise2D(x-1, y+1) + noise2D(x+1, y+1)) / 16.0f;
    float sides = (noise2D(x-1, y) + noise2D(x+1, y) + noise2D(x, y-1) + noise2D(x, y+1)) / 8.0f;
    float center = noise2D(x, y) / 4.0f;
    return corners + sides + center;
}

static float interpolatedNoise(float x, float y) {
    int intX = (int)x;
    int intY = (int)y;
    float fracX = x - intX;
    float fracY = y - intY;

    float v1 = smoothNoise2D(intX, intY);
    float v2 = smoothNoise2D(intX + 1, intY);
    float v3 = smoothNoise2D(intX, intY + 1);
    float v4 = smoothNoise2D(intX + 1, intY + 1);

    float i1 = v1 + (v2 - v1) * fracX;
    float i2 = v3 + (v4 - v3) * fracX;
    return i1 + (i2 - i1) * fracY;
}

static float perlinNoise(float x, float y, float freq, float amp) {
    return interpolatedNoise(x * freq, y * freq) * amp;
}

static void generateTerrain() {
    for (int z = 0; z < TERRAIN_SIZE; z++) {
        for (int x = 0; x < TERRAIN_SIZE; x++) {
            float h = 0;
            h += perlinNoise((float)x, (float)z, 0.01f, TERRAIN_HEIGHT_MAX * 0.7f);
            h += perlinNoise((float)x, (float)z, 0.03f, TERRAIN_HEIGHT_MAX * 0.2f);
            h += perlinNoise((float)x, (float)z, 0.06f, TERRAIN_HEIGHT_MAX * 0.08f);
            h += perlinNoise((float)x, (float)z, 0.12f, TERRAIN_HEIGHT_MAX * 0.02f);
            // 中心区域平坦（跑道）
            float cx = (float)(x - TERRAIN_SIZE/2);
            float cz = (float)(z - TERRAIN_SIZE/2);
            float distFromCenter = sqrtf(cx*cx + cz*cz) * TERRAIN_SCALE;
            float flattenFactor = 1.0f;
            if (distFromCenter < 200.0f) {
                flattenFactor = distFromCenter / 200.0f;
                flattenFactor = flattenFactor * flattenFactor;
            }
            g_state.terrain[z][x] = h * flattenFactor + 2.0f;
        }
    }
}

static void generateClouds() {
    for (int i = 0; i < MAX_CLOUDS; i++) {
        float angle = ((float)rand() / RAND_MAX) * 6.28318f;
        float dist = 200.0f + ((float)rand() / RAND_MAX) * 800.0f;
        g_clouds[i].x = cosf(angle) * dist;
        g_clouds[i].z = sinf(angle) * dist;
        g_clouds[i].y = 80.0f + ((float)rand() / RAND_MAX) * 120.0f;
        g_clouds[i].size = 2.0f + ((float)rand() / RAND_MAX) * 8.0f;
    }
}

void engine_init(int screenW, int screenH) {
    memset(&g_state, 0, sizeof(g_state));
    g_state.screenWidth = (float)screenW;
    g_state.screenHeight = (float)screenH;

    // 初始位置：跑道上方
    g_state.plane.position = Vec3(0, 50.0f, 0);
    g_state.plane.velocity = Vec3(0, 0, 60.0f);
    g_state.plane.pitch = 0.0f;
    g_state.plane.roll = 0.0f;
    g_state.plane.yaw = 0.0f;
    g_state.plane.throttle = 0.6f;
    g_state.plane.speed = 60.0f;
    g_state.plane.altitude = 50.0f;
    g_state.engineStarted = true;

    generateTerrain();
    generateClouds();
}

float getTerrainHeight(float worldX, float worldZ) {
    int tx = (int)(worldX / TERRAIN_SCALE + TERRAIN_SIZE / 2);
    int tz = (int)(worldZ / TERRAIN_SCALE + TERRAIN_SIZE / 2);
    if (tx < 0) tx = 0;
    if (tz < 0) tz = 0;
    if (tx >= TERRAIN_SIZE - 1) tx = TERRAIN_SIZE - 2;
    if (tz >= TERRAIN_SIZE - 1) tz = TERRAIN_SIZE - 2;

    float fx = (worldX / TERRAIN_SCALE + TERRAIN_SIZE / 2) - tx;
    float fz = (worldZ / TERRAIN_SCALE + TERRAIN_SIZE / 2) - tz;

    float h00 = g_state.terrain[tz][tx];
    float h10 = g_state.terrain[tz][tx+1];
    float h01 = g_state.terrain[tz+1][tx];
    float h11 = g_state.terrain[tz+1][tx+1];

    return h00 * (1-fx)*(1-fz) + h10 * fx*(1-fz) + h01 * (1-fx)*fz + h11 * fx*fz;
}

void engine_update(float dt) {
    if (dt > 0.1f) dt = 0.1f; // 防止大帧跳跃

    PlaneState& p = g_state.plane;

    // 油门控制
    float targetSpeed = 30.0f + p.throttle * 170.0f; // 30~200 m/s
    float speedDiff = targetSpeed - p.speed;
    p.speed += speedDiff * dt * 1.5f;

    // 俯仰和横滚控制
    float pitchInput = -g_state.joystickY * 1.2f;
    float rollInput = g_state.joystickX * 1.5f;

    p.pitch += pitchInput * dt;
    p.roll += rollInput * dt;

    // 限制角度
    if (p.pitch > 1.2f) p.pitch = 1.2f;
    if (p.pitch < -1.2f) p.pitch = -1.2f;
    if (p.roll > 1.5f) p.roll = 1.5f;
    if (p.roll < -1.5f) p.roll = -1.5f;

    // 自动回正（无输入时）
    if (fabsf(g_state.joystickY) < 0.05f) {
        p.pitch *= 0.98f;
    }
    if (fabsf(g_state.joystickX) < 0.05f) {
        p.roll *= 0.96f;
    }

    // 偏航随横滚变化
    p.yaw += p.roll * dt * 0.8f;

    // 俯仰影响垂直速度
    p.velocity.y += sinf(p.pitch) * p.speed * dt * 0.5f;
    // 重力
    p.velocity.y -= 9.8f * dt;

    // 水平速度（飞机朝向）
    float forwardX = sinf(p.yaw) * cosf(p.pitch);
    float forwardZ = cosf(p.yaw) * cosf(p.pitch);
    p.velocity.x = forwardX * p.speed;
    p.velocity.z = forwardZ * p.speed;

    // 更新位置
    p.position.x += p.velocity.x * dt;
    p.position.y += p.velocity.y * dt;
    p.position.z += p.velocity.z * dt;

    // 地形碰撞
    float groundH = getTerrainHeight(p.position.x, p.position.z);
    if (p.position.y < groundH + 2.0f) {
        p.position.y = groundH + 2.0f;
        if (p.velocity.y < 0) p.velocity.y = 0;
        // 碰撞警告
        p.speed *= 0.95f;
    }

    // 高度上限
    if (p.position.y > 500.0f) {
        p.position.y = 500.0f;
        p.velocity.y = 0;
    }

    p.altitude = p.position.y - getTerrainHeight(p.position.x, p.position.z);

    // 云层移动
    for (int i = 0; i < MAX_CLOUDS; i++) {
        g_clouds[i].x += 5.0f * dt;
        if (g_clouds[i].x > 1000.0f) g_clouds[i].x -= 2000.0f;
    }

    g_state.gameTime += dt;
}

void engine_set_joystick(float x, float y) {
    g_state.joystickX = x;
    g_state.joystickY = y;
}

void engine_set_throttle(float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    g_state.plane.throttle = t;
}

void engine_toggle_engine() {
    g_state.engineStarted = !g_state.engineStarted;
}

const GameState& engine_get_state() {
    return g_state;
}

const CloudData* engine_get_clouds() {
    return g_clouds;
}