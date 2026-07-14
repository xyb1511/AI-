#include <jni.h>
#include "game_engine.h"

// 声明 renderer 中的函数
extern void render_init();
extern void render_frame(const GameState& state);
extern void render_build_scene(const GameState& state);
extern void render_cleanup();
extern const CloudData* engine_get_clouds();

static bool g_sceneBuilt = false;

extern "C" {

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeInit(JNIEnv* env, jclass clazz, jint w, jint h) {
    engine_init(w, h);
    render_init();
    g_sceneBuilt = false;
}

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeResize(JNIEnv* env, jclass clazz, jint w, jint h) {
    // 屏幕尺寸变化
    GameState& state = const_cast<GameState&>(engine_get_state());
    state.screenWidth = (float)w;
    state.screenHeight = (float)h;
}

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeStep(JNIEnv* env, jclass clazz, jfloat dt) {
    engine_update(dt);
}

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeRender(JNIEnv* env, jclass clazz) {
    const GameState& state = engine_get_state();
    if (!g_sceneBuilt) {
        render_build_scene(state);
        g_sceneBuilt = true;
    }
    render_frame(state);
}

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeSetJoystick(JNIEnv* env, jclass clazz, jfloat x, jfloat y) {
    engine_set_joystick(x, y);
}

JNIEXPORT void JNICALL
Java_com_simulation_plane_GameLibJNI_nativeSetThrottle(JNIEnv* env, jclass clazz, jfloat t) {
    engine_set_throttle(t);
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetAltitude(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.altitude;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetSpeed(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.speed;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetThrottle(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.throttle;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetPitch(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.pitch;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetRoll(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.roll;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetYaw(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.yaw;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetPosX(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.position.x;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetPosY(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.position.y;
}

JNIEXPORT jfloat JNICALL
Java_com_simulation_plane_GameLibJNI_nativeGetPosZ(JNIEnv* env, jclass clazz) {
    return engine_get_state().plane.position.z;
}

} // extern "C"