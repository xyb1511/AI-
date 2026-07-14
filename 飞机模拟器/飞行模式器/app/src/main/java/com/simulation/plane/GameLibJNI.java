package com.simulation.plane;

public class GameLibJNI {
    static {
        System.loadLibrary("HelloJni");
    }

    public static native void nativeInit(int w, int h);
    public static native void nativeResize(int w, int h);
    public static native void nativeStep(float dt);
    public static native void nativeRender();
    public static native void nativeSetJoystick(float x, float y);
    public static native void nativeSetThrottle(float t);

    public static native float nativeGetAltitude();
    public static native float nativeGetSpeed();
    public static native float nativeGetThrottle();
    public static native float nativeGetPitch();
    public static native float nativeGetRoll();
    public static native float nativeGetYaw();
    public static native float nativeGetPosX();
    public static native float nativeGetPosY();
    public static native float nativeGetPosZ();
}