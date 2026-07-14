#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <math.h>

// 数学工具
struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return Vec3(a.x+b.x, a.y+b.y, a.z+b.z); }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return Vec3(a.x-b.x, a.y-b.y, a.z-b.z); }
inline Vec3 operator*(const Vec3& a, float s) { return Vec3(a.x*s, a.y*s, a.z*s); }
inline float dot(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}
inline Vec3 normalize(const Vec3& v) {
    float len = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
    if (len < 0.0001f) return Vec3(0,1,0);
    return Vec3(v.x/len, v.y/len, v.z/len);
}
inline float length(const Vec3& v) { return sqrtf(v.x*v.x + v.y*v.y + v.z*v.z); }

// 4x4 矩阵 (列主序)
struct Mat4 {
    float m[16];
    Mat4() {
        for (int i = 0; i < 16; i++) m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
};

Mat4 mat4_perspective(float fovY, float aspect, float nearZ, float farZ);
Mat4 mat4_lookat(const Vec3& eye, const Vec3& center, const Vec3& up);
Mat4 mat4_rotation_x(float angle);
Mat4 mat4_rotation_y(float angle);
Mat4 mat4_rotation_z(float angle);
Mat4 mat4_translation(const Vec3& v);
Mat4 mat4_multiply(const Mat4& a, const Mat4& b);

// 飞机状态
struct PlaneState {
    Vec3 position;      // 世界坐标
    Vec3 velocity;      // 速度
    float pitch;        // 俯仰角 (弧度)
    float roll;         // 横滚角 (弧度)
    float yaw;          // 偏航角 (弧度)
    float throttle;     // 油门 0~1
    float speed;        // 当前速度
    float altitude;     // 高度
};

// 地形
#define TERRAIN_SIZE 128
#define TERRAIN_SCALE 4.0f
#define TERRAIN_HEIGHT_MAX 80.0f

// 游戏状态
struct GameState {
    PlaneState plane;
    float terrain[TERRAIN_SIZE][TERRAIN_SIZE];
    float joystickX;    // -1 ~ 1
    float joystickY;    // -1 ~ 1
    float screenWidth;
    float screenHeight;
    float gameTime;
    bool engineStarted;
};

// 顶点数据
struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b, a;
};

// 核心引擎函数
void engine_init(int screenW, int screenH);
void engine_update(float dt);
void engine_set_joystick(float x, float y);
void engine_set_throttle(float t);
void engine_toggle_engine();
const GameState& engine_get_state();
const CloudData* engine_get_clouds();
float getTerrainHeight(float worldX, float worldZ);

// 渲染函数
void render_init();
void render_frame(const GameState& state);
void render_cleanup();

// 云端数据
struct CloudData {
    float x, y, z;
    float size;
};

#define MAX_CLOUDS 60

#endif