package com.adrenoforge.launcher;

import android.app.Activity;
import android.content.Context;
import android.content.res.AssetManager;
import android.media.AudioAttributes;
import android.os.Build;
import android.os.Bundle;
import android.os.CombinedVibration;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.os.VibrationAttributes;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;

import org.json.JSONObject;

public class MainActivity extends Activity implements SurfaceHolder.Callback, Runnable {
    static {
        System.loadLibrary("adrenoforge_jni");
    }

    private native void nativeStart(Surface surface, AssetManager assetManager);
    private native void nativeStop();
    private native void nativeStartGame();
    private native void nativeRestartGame();
    private native void nativeSetPaused(boolean paused);
    private native void nativeSetTargetFps(int fps);
    private native void nativeSetMuted(boolean muted);
    private native void nativeSwitchCartridge();
    private native void nativeCycleSkin();
    private native void nativeToggleKidsMode();
    private native void nativeNextLevel();
    private native void nativeSetInput(int buttonsMask, float stickX, float stickY);
    private native int nativePollHapticsMs();
    private native String nativeGetStatsJson();

    private HudOverlayView hudView;
    private Handler uiHandler;
    private Vibrator vibrator;
    private VibratorManager vibratorManager;
    private long activeHapticUntilMs = 0L;
    private int activeHapticPriority = 0;
    private int uiPollTick = 0;
    private int buttonsMask = 0;
    private float stickX = 0f;
    private float stickY = 0f;
    private boolean isPaused = false;
    private int targetFps = 120;
    private boolean isMuted = false;

    // Bit positions matching adrenoforge::Button enum
    private static final int BTN_A = 1 << 0;
    private static final int BTN_B = 1 << 1;
    private static final int BTN_X = 1 << 2;
    private static final int BTN_Y = 1 << 3;
    private static final int BTN_L1 = 1 << 4;
    private static final int BTN_R1 = 1 << 5;
    private static final int BTN_SELECT = 1 << 13;

    private void fireVibrationEffect(VibrationEffect effect) {
        if (effect == null) return;
        try {
            if (Build.VERSION.SDK_INT >= 33 && vibratorManager != null) {
                VibrationAttributes attrs = new VibrationAttributes.Builder()
                        .setUsage(VibrationAttributes.USAGE_MEDIA)
                        .build();
                vibratorManager.vibrate(CombinedVibration.createParallel(effect), attrs);
            } else if (vibrator != null && vibrator.hasVibrator()) {
                AudioAttributes aa = new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_GAME)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                        .build();
                vibrator.vibrate(effect, aa);
            }
            // Also drive any external gamepad rumble motors if attached!
            if (Build.VERSION.SDK_INT >= 31) {
                for (int id : InputDevice.getDeviceIds()) {
                    InputDevice dev = InputDevice.getDevice(id);
                    if (dev != null && (dev.getSources() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD) {
                        VibratorManager dvm = dev.getVibratorManager();
                        if (dvm != null && dvm.getVibratorIds().length > 0) {
                            dvm.vibrate(CombinedVibration.createParallel(effect));
                        }
                    }
                }
            }
        } catch (Throwable ignored) {}
    }

    private void playHapticPattern(int packed) {
        if (packed <= 0) return;
        int pat = (packed >>> 16) & 0xFFFF;
        int fallbackMs = packed & 0xFFFF;
        int priority = (pat > 0) ? pat : 3;
        long now = SystemClock.uptimeMillis();
        // Do not let tiny ticks interrupt a heavy SmashCrunch or BoostIgnite waveform already vibrating!
        if (now < activeHapticUntilMs && priority < activeHapticPriority) {
            return;
        }
        VibrationEffect effect;
        long durMs;
        switch (pat) {
            case 1: // CrystalTick: crisp light jewel chime tick
                effect = VibrationEffect.createOneShot(26, 150);
                durMs = 26;
                break;
            case 2: // JumpPop: springy suspension launch pop
                effect = VibrationEffect.createWaveform(new long[]{0, 40, 14, 26}, new int[]{0, 220, 0, 135}, -1);
                durMs = 80;
                break;
            case 3: // LandThud: solid 4-wheel touchdown thump
                effect = VibrationEffect.createOneShot(48, 205);
                durMs = 48;
                break;
            case 4: // StarPickup: celebratory double-beat chime
                effect = VibrationEffect.createWaveform(new long[]{0, 42, 22, 54}, new int[]{0, 200, 0, 245}, -1);
                durMs = 118;
                break;
            case 5: // BoostPurr: rhythmic sustained engine turbine pulse while boosting
                effect = VibrationEffect.createWaveform(new long[]{0, 58, 22, 46}, new int[]{0, 155, 0, 115}, -1);
                durMs = 126;
                break;
            case 6: // BoostIgnite: deep roaring turbine ignition surge (~500ms!)
                effect = VibrationEffect.createWaveform(
                        new long[]{0, 95, 20, 115, 20, 120, 25, 110},
                        new int[]{0, 255, 150, 230, 130, 190, 95, 125}, -1);
                durMs = 505;
                break;
            case 7: // SmashCrunch: heavy crunchy double-punch when shattering 3D obstacles / ground slam!
                effect = VibrationEffect.createWaveform(
                        new long[]{0, 82, 20, 72, 18, 48},
                        new int[]{0, 255, 0, 248, 0, 165}, -1);
                durMs = 240;
                break;
            case 8: // DamageHit: sharp triple-buzz collision warning
                effect = VibrationEffect.createWaveform(
                        new long[]{0, 90, 26, 85, 26, 65},
                        new int[]{0, 255, 0, 240, 0, 185}, -1);
                durMs = 292;
                break;
            case 9: // VictoryFanfare: celebratory rhythmic ta-da-DAAA!
                effect = VibrationEffect.createWaveform(
                        new long[]{0, 75, 45, 75, 45, 195},
                        new int[]{0, 215, 0, 235, 0, 255}, -1);
                durMs = 435;
                break;
            default: {
                int ms = Math.max(24, Math.min(fallbackMs, 300));
                effect = VibrationEffect.createOneShot(ms, 235);
                durMs = ms;
                break;
            }
        }
        activeHapticPriority = priority;
        activeHapticUntilMs = now + durMs;
        fireVibrationEffect(effect);
    }

    @Override
    public void run() {
        try {
            int vibPacked = nativePollHapticsMs();
            if (vibPacked != 0) {
                playHapticPattern(vibPacked);
            }
            if ((uiPollTick++ & 1) == 0) {
                JSONObject j = new JSONObject(nativeGetStatsJson());
                if (hudView != null) {
                    hudView.muted = isMuted;
                    hudView.updateFromJson(j);
                }
            }
        } catch (Throwable ignored) {}
        uiHandler.postDelayed(this, 12);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setRefreshRate(120.0f);

        if (Build.VERSION.SDK_INT >= 31) {
            vibratorManager = (VibratorManager) getSystemService(Context.VIBRATOR_MANAGER_SERVICE);
            if (vibratorManager != null) vibrator = vibratorManager.getDefaultVibrator();
        }
        if (vibrator == null) {
            vibrator = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
        }
        uiHandler = new Handler(Looper.getMainLooper());

        FrameLayout root = new FrameLayout(this);

        // 1. Direct Zero-Copy Vulkan 1.3 Swapchain SurfaceView
        SurfaceView sv = new SurfaceView(this);
        sv.setFocusable(true);
        sv.setFocusableInTouchMode(true);
        sv.setDefaultFocusHighlightEnabled(false);
        sv.getHolder().addCallback(this);
        root.addView(sv, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        // 2. Hardware-Accelerated 4-Screen Cyberpunk Glassmorphic UI Overlay
        hudView = new HudOverlayView(this);
        root.addView(hudView, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        setContentView(root);
        sv.requestFocus();
        hideSystemUI();
    }

    private void setRefreshRate(float hz) {
        try {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.preferredRefreshRate = hz;
            getWindow().setAttributes(lp);
        } catch (Throwable ignored) {}
    }

    private void hideSystemUI() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
    }

    private void pushInput() {
        nativeSetInput(buttonsMask, stickX, stickY);
    }

    private void togglePause() {
        if ("TITLE".equals(hudView.mode) || "VICTORY".equals(hudView.mode) || "DEFEAT".equals(hudView.mode)) {
            return;
        }
        isPaused = !isPaused;
        nativeSetPaused(isPaused);
    }

    private void executePauseItem(int idx) {
        boolean isNpd = (hudView != null && hudView.isNpdMode());
        if (idx == 0) {
            isPaused = false;
            nativeSetPaused(false);
        } else if (idx == 1) {
            isPaused = false;
            nativeRestartGame();
        } else if (idx == 2) {
            if (isNpd) {
                nativeToggleKidsMode();
            } else {
                targetFps = (targetFps == 120) ? 60 : 120;
                nativeSetTargetFps(targetFps);
                setRefreshRate((float) targetFps);
            }
        } else if (idx == 3) {
            if (isNpd) {
                nativeCycleSkin();
            } else {
                hudView.showPerf = !hudView.showPerf;
                hudView.invalidate();
            }
        } else if (idx == 4) {
            isMuted = !isMuted;
            nativeSetMuted(isMuted);
            hudView.muted = isMuted;
            hudView.invalidate();
        } else if (idx == 5) {
            isPaused = false;
            nativeSwitchCartridge();
        }
    }

    @Override
    public boolean onGenericMotionEvent(MotionEvent ev) {
        if ((ev.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
            float x = ev.getAxisValue(MotionEvent.AXIS_X);
            float y = ev.getAxisValue(MotionEvent.AXIS_Y);
            stickX = Math.abs(x) < 0.14f ? 0f : x;
            stickY = Math.abs(y) < 0.14f ? 0f : y;
            pushInput();
            return true;
        }
        return super.onGenericMotionEvent(ev);
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (event.getRepeatCount() > 0 && !isPaused) {
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_START || keyCode == KeyEvent.KEYCODE_ESCAPE) {
            togglePause();
            return true;
        }
        if (isPaused) {
            if (keyCode == KeyEvent.KEYCODE_DPAD_UP) {
                hudView.pauseCursor = (hudView.pauseCursor + 5) % 6;
                hudView.invalidate();
                return true;
            }
            if (keyCode == KeyEvent.KEYCODE_DPAD_DOWN) {
                hudView.pauseCursor = (hudView.pauseCursor + 1) % 6;
                hudView.invalidate();
                return true;
            }
            if (keyCode == KeyEvent.KEYCODE_BUTTON_A || keyCode == KeyEvent.KEYCODE_ENTER) {
                executePauseItem(hudView.pauseCursor);
                return true;
            }
            if (keyCode == KeyEvent.KEYCODE_BUTTON_B) {
                togglePause();
                return true;
            }
            return true;
        }

        if (keyCode == KeyEvent.KEYCODE_BUTTON_R1) {
            nativeSwitchCartridge();
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_SELECT) {
            buttonsMask |= BTN_SELECT; pushInput(); return true;
        }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_A) {
            if ("TITLE".equals(hudView.mode) || "VICTORY".equals(hudView.mode) || "DEFEAT".equals(hudView.mode)) {
                nativeStartGame();
            }
            buttonsMask |= BTN_A; pushInput(); return true;
        }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_B) { buttonsMask |= BTN_B; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_X) { buttonsMask |= BTN_X; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_Y) { buttonsMask |= BTN_Y; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_L1) { buttonsMask |= BTN_L1; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_R2) { buttonsMask |= (1 << 7); pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT) { stickX = -1f; buttonsMask |= (1 << 10); pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT) { stickX = 1f; buttonsMask |= (1 << 11); pushInput(); return true; }
        return super.onKeyDown(keyCode, event);
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_BUTTON_A) { buttonsMask &= ~BTN_A; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_B) { buttonsMask &= ~BTN_B; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_X) { buttonsMask &= ~BTN_X; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_Y) { buttonsMask &= ~BTN_Y; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_L1) { buttonsMask &= ~BTN_L1; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_R2) { buttonsMask &= ~(1 << 7); pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_SELECT) { buttonsMask &= ~BTN_SELECT; pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT) { stickX = 0f; buttonsMask &= ~(1 << 10); pushInput(); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT) { stickX = 0f; buttonsMask &= ~(1 << 11); pushInput(); return true; }
        return super.onKeyUp(keyCode, event);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        float x = event.getX();
        float y = event.getY();
        boolean isNpd = (hudView != null && hudView.isNpdMode());
        if (event.getAction() == MotionEvent.ACTION_DOWN) {
            if ("TITLE".equals(hudView.mode)) {
                if (hudView.rectSwitchBtn.contains(x, y)) {
                    nativeSwitchCartridge();
                } else if (isNpd && hudView.rectSkinBtn.contains(x, y)) {
                    nativeCycleSkin();
                } else if (isNpd && hudView.rectKidsBtn.contains(x, y)) {
                    nativeToggleKidsMode();
                } else {
                    nativeStartGame();
                }
                return true;
            }
            if ("PAUSED".equals(hudView.mode)) {
                for (int i = 0; i < 6; i++) {
                    if (hudView.rectPauseItems[i].contains(x, y)) {
                        hudView.pauseCursor = i;
                        executePauseItem(i);
                        return true;
                    }
                }
                return true;
            }
            if ("VICTORY".equals(hudView.mode) || "DEFEAT".equals(hudView.mode)) {
                if (isNpd && "VICTORY".equals(hudView.mode)) {
                    if (hudView.rectReplayBtn.contains(x, y)) {
                        nativeRestartGame();
                    } else {
                        nativeNextLevel();
                    }
                } else {
                    nativeRestartGame();
                }
                return true;
            }
            if (hudView.rectPauseBtn.contains(x, y)) {
                togglePause();
                return true;
            }
            if (isNpd) {
                if (hudView.rectBoostBtn.contains(x, y)) {
                    // One-tap Super Nitro Turbo Boost button!
                    buttonsMask |= BTN_Y;
                    pushInput();
                    return true;
                }
                // Kid-friendly one-tap screen jump & double-jump!
                buttonsMask |= BTN_A;
                pushInput();
                return true;
            }
            // Intuitive touch fallback for action cartridges
            float w = getWindow().getDecorView().getWidth();
            if (x < w * 0.28f) stickX = -0.9f;
            else if (x > w * 0.72f) stickX = 0.9f;
            else buttonsMask |= (BTN_X | BTN_L1);
            pushInput();
        } else if (event.getAction() == MotionEvent.ACTION_UP) {
            stickX = 0f;
            buttonsMask &= ~(BTN_A | BTN_X | BTN_Y | BTN_L1);
            pushInput();
        }
        return true;
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        nativeStart(holder.getSurface(), getAssets());
        uiHandler.postDelayed(this, 65);
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {}

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        uiHandler.removeCallbacks(this);
        nativeStop();
    }
}
