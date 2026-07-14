package com.simulation.plane;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class GameView extends GLSurfaceView {

    private GameRenderer renderer;
    private float joystickX = 0f;
    private float joystickY = 0f;
    private float throttle = 0.6f;

    private int pointerIdJoystick = -1;
    private int pointerIdThrottle = -1;
    private float joystickBaseX = 0f;
    private float joystickBaseY = 0f;
    private float joystickStartX = 0f;
    private float joystickStartY = 0f;

    public GameView(Context context) {
        super(context);
        setEGLContextClientVersion(2);
        renderer = new GameRenderer();
        setRenderer(renderer);
        setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        int pointerIndex = event.getActionIndex();
        int pointerId = event.getPointerId(pointerIndex);
        float x = event.getX(pointerIndex);
        float y = event.getY(pointerIndex);
        float w = getWidth();
        float h = getHeight();

        switch (action) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN:
                // 左半屏 = 摇杆，右半屏 = 油门
                if (x < w * 0.5f) {
                    if (pointerIdJoystick == -1) {
                        pointerIdJoystick = pointerId;
                        joystickStartX = x;
                        joystickStartY = y;
                        joystickBaseX = w * 0.15f;
                        joystickBaseY = h * 0.78f;
                    }
                } else {
                    if (pointerIdThrottle == -1) {
                        pointerIdThrottle = pointerId;
                        updateThrottleFromTouch(y, h);
                    }
                }
                break;

            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < event.getPointerCount(); i++) {
                    int pid = event.getPointerId(i);
                    float px = event.getX(i);
                    float py = event.getY(i);

                    if (pid == pointerIdJoystick) {
                        float dx = px - joystickStartX;
                        float dy = py - joystickStartY;
                        float maxDist = w * 0.12f;
                        float dist = (float) Math.sqrt(dx * dx + dy * dy);
                        if (dist > maxDist) {
                            dx = dx / dist * maxDist;
                            dy = dy / dist * maxDist;
                        }
                        joystickX = dx / maxDist;
                        joystickY = dy / maxDist;
                        GameLibJNI.nativeSetJoystick(joystickX, joystickY);
                    } else if (pid == pointerIdThrottle) {
                        updateThrottleFromTouch(py, h);
                    }
                }
                break;

            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
            case MotionEvent.ACTION_CANCEL:
                if (pointerId == pointerIdJoystick) {
                    pointerIdJoystick = -1;
                    joystickX = 0f;
                    joystickY = 0f;
                    GameLibJNI.nativeSetJoystick(0f, 0f);
                } else if (pointerId == pointerIdThrottle) {
                    pointerIdThrottle = -1;
                }
                break;
        }
        return true;
    }

    private void updateThrottleFromTouch(float y, float h) {
        float barBottom = h * 0.9f;
        float barTop = h * 0.3f;
        float t = (barBottom - y) / (barBottom - barTop);
        if (t < 0f) t = 0f;
        if (t > 1f) t = 1f;
        throttle = t;
        GameLibJNI.nativeSetThrottle(t);
    }

    public float getJoystickX() { return joystickX; }
    public float getJoystickY() { return joystickY; }
    public float getThrottle() { return throttle; }

    private static class GameRenderer implements GLSurfaceView.Renderer {

        private long lastTime = 0;

        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            // 初始化在 onSurfaceChanged 中调用
        }

        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            GameLibJNI.nativeInit(width, height);
            lastTime = System.nanoTime();
        }

        @Override
        public void onDrawFrame(GL10 gl) {
            long now = System.nanoTime();
            float dt = (now - lastTime) / 1000000000f;
            lastTime = now;

            if (dt > 0.1f) dt = 0.1f;
            if (dt <= 0f) dt = 0.016f;

            GameLibJNI.nativeStep(dt);
            GameLibJNI.nativeRender();
        }
    }
}