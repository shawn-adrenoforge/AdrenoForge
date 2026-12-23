package com.adrenoforge.launcher;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.View;

import org.json.JSONObject;

import java.io.InputStream;

public class HudOverlayView extends View {
    public String mode = "TITLE";
    public String title = "NEON RAIN HARBOR";
    public String gpuName = "Adreno (TM) 740";
    public String tfLabel = "PRE_ROT_90";
    public String luauMode = "ARM64-JIT";
    public String banner = "";
    public String bossName = "";
    public int hp = 100, maxHp = 100;
    public int energy = 1, maxEnergy = 3;
    public int combo = 0, maxCombo = 0, parries = 0;
    public int wave = 1, totalWaves = 4;
    public int targetFps = 120, reloads = 0, bossPhase = 1;
    public float fps = 120f, gpuMs = 3.5f, clearTime = 0f;
    public float bossHp = 0f, bossMaxHp = 0f, bossPosture = 0f, bossMaxPosture = 100f;
    public float beatPhase = 0f, beatFlash = 0f, magnetSec = 0f;
    public int crystals = 0, airJumps = 1;
    public boolean hasShield = false;
    public boolean showPerf = false;
    public boolean muted = false;
    public int pauseCursor = 0;

    // Hit-test rectangles for touch interaction
    public final RectF rectStartBtn = new RectF();
    public final RectF rectPauseBtn = new RectF();
    public final RectF rectSwitchBtn = new RectF();
    public final RectF[] rectPauseItems = new RectF[] {
        new RectF(), new RectF(), new RectF(), new RectF(), new RectF(), new RectF()
    };
    public final RectF rectReplayBtn = new RectF();

    private Bitmap portraitBmp;
    private final Paint pFill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pStroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pText = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path tmpPath = new Path();
    private long startMs = System.currentTimeMillis();

    public HudOverlayView(Context ctx) {
        super(ctx);
        pStroke.setStyle(Paint.Style.STROKE);
        try {
            InputStream is = ctx.getAssets().open("ui/kai09_portrait.png");
            portraitBmp = BitmapFactory.decodeStream(is);
            is.close();
        } catch (Throwable ignored) {}
    }

    public void updateFromJson(JSONObject j) {
        if (j == null) return;
        mode = j.optString("mode", mode);
        title = j.optString("title", title);
        gpuName = j.optString("gpu", gpuName);
        tfLabel = j.optString("tf", tfLabel);
        luauMode = j.optString("luau", luauMode);
        banner = j.optString("banner", "");
        bossName = j.optString("boss_name", "");
        hp = j.optInt("hp", hp);
        maxHp = Math.max(1, j.optInt("max_hp", maxHp));
        energy = j.optInt("energy", energy);
        maxEnergy = Math.max(1, j.optInt("max_energy", maxEnergy));
        combo = j.optInt("combo", combo);
        maxCombo = j.optInt("max_combo", maxCombo);
        parries = j.optInt("parries", parries);
        wave = j.optInt("wave", wave);
        totalWaves = Math.max(1, j.optInt("total_waves", totalWaves));
        targetFps = j.optInt("target_fps", targetFps);
        reloads = j.optInt("reloads", reloads);
        bossPhase = j.optInt("boss_phase", bossPhase);
        fps = (float) j.optDouble("fps", fps);
        gpuMs = (float) j.optDouble("gpu_ms", gpuMs);
        clearTime = (float) j.optDouble("clear_time", clearTime);
        bossHp = (float) j.optDouble("boss_hp", 0.0);
        bossMaxHp = (float) j.optDouble("boss_max_hp", 0.0);
        bossPosture = (float) j.optDouble("boss_posture", 0.0);
        bossMaxPosture = Math.max(1f, (float) j.optDouble("boss_max_posture", 100.0));
        beatPhase = (float) j.optDouble("beat_phase", beatPhase);
        beatFlash = (float) j.optDouble("beat_flash", 0.0);
        crystals = j.optInt("crystals", crystals);
        airJumps = j.optInt("air_jumps", 1);
        hasShield = (j.optInt("has_shield", 0) != 0);
        magnetSec = (float) j.optDouble("magnet_sec", 0.0);
        invalidate();
    }

    private void drawAngledBox(Canvas c, float x, float y, float w, float h, float cut, int fillColor, int strokeColor, float strokeW) {
        tmpPath.reset();
        tmpPath.moveTo(x + cut, y);
        tmpPath.lineTo(x + w, y);
        tmpPath.lineTo(x + w - cut, y + h);
        tmpPath.lineTo(x, y + h);
        tmpPath.close();
        pFill.setShader(null);
        pFill.setColor(fillColor);
        c.drawPath(tmpPath, pFill);
        if (strokeW > 0f) {
            pStroke.setColor(strokeColor);
            pStroke.setStrokeWidth(strokeW);
            c.drawPath(tmpPath, pStroke);
        }
    }

    private String computeRank() {
        int score = 0;
        if (clearTime > 0f && clearTime < 150f) score += 2;
        if (maxCombo >= 20) score += 2; else if (maxCombo >= 10) score += 1;
        if (parries >= 4) score += 2; else if (parries >= 2) score += 1;
        if (hp >= 60) score += 1;
        if (score >= 6) return "S";
        if (score >= 4) return "A";
        if (score >= 2) return "B";
        return "C";
    }

    private String formatTime(float sec) {
        int s = Math.max(0, (int) sec);
        return String.format("%02d:%02d", s / 60, s % 60);
    }

    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        final float W = getWidth();
        final float H = getHeight();
        if (W <= 0 || H <= 0) return;
        final float s = H / 1080f; // Reference scale for 1920x1080
        final float pulse = 0.5f + 0.5f * (float) Math.sin((System.currentTimeMillis() - startMs) * 0.005);

        if ("TITLE".equals(mode)) {
            drawTitleScreen(c, W, H, s, pulse);
        } else if ("PAUSED".equals(mode)) {
            drawCombatHud(c, W, H, s, pulse);
            drawPauseOverlay(c, W, H, s);
        } else if ("VICTORY".equals(mode) || "DEFEAT".equals(mode)) {
            drawCombatHud(c, W, H, s, pulse);
            drawEndOverlay(c, W, H, s, "VICTORY".equals(mode), pulse);
        } else {
            drawCombatHud(c, W, H, s, pulse);
        }
    }

    private void drawTitleScreen(Canvas c, float W, float H, float s, float pulse) {
        // Subtle cinematic vignette veil so live rainy harbor & KAI-09 shine behind
        pFill.setShader(new LinearGradient(0, 0, 0, H,
            Color.argb(150, 5, 10, 22), Color.argb(185, 4, 8, 18), Shader.TileMode.CLAMP));
        c.drawRect(0, 0, W, H, pFill);
        pFill.setShader(null);

        // Top badges
        drawAngledBox(c, 36 * s, 28 * s, 390 * s, 54 * s, 12 * s, Color.argb(190, 8, 16, 32), Color.rgb(34, 211, 238), 2.5f * s);
        pText.setTypeface(Typeface.MONOSPACE);
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(24 * s);
        pText.setColor(Color.rgb(125, 249, 255));
        c.drawText("120HZ VULKAN ZERO-COPY", 58 * s, 63 * s, pText);

        rectSwitchBtn.set(W - 350 * s, 28 * s, W - 36 * s, 82 * s);
        drawAngledBox(c, rectSwitchBtn.left, rectSwitchBtn.top, rectSwitchBtn.width(), rectSwitchBtn.height(), 12 * s,
            Color.argb(195, 20, 14, 38), Color.rgb(236, 72, 153), 2.5f * s);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setColor(Color.WHITE);
        c.drawText("切卡带 [R1]", rectSwitchBtn.centerX(), rectSwitchBtn.centerY() + 8 * s, pText);

        boolean isNpd = (title != null && title.contains("Neon Pulse Dash"));
        // Neon metallic Title Typography
        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(116 * s);
        String heroTitle = isNpd ? "NEON PULSE DASH" : "NEON RAIN HARBOR";
        pText.setColor(Color.argb(150, isNpd ? 255 : 236, isNpd ? 196 : 72, isNpd ? 0 : 153));
        c.drawText(heroTitle, W * 0.5f + 5 * s, H * 0.34f + 5 * s, pText);
        pText.setShader(new LinearGradient(W * 0.25f, H * 0.22f, W * 0.75f, H * 0.38f,
            Color.rgb(0, 245, 255), isNpd ? Color.rgb(255, 208, 0) : Color.rgb(244, 114, 182), Shader.TileMode.CLAMP));
        c.drawText(heroTitle, W * 0.5f, H * 0.34f, pText);
        pText.setShader(null);

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextSize(28 * s);
        pText.setColor(Color.rgb(190, 225, 255));
        c.drawText(isNpd
            ? "霓虹脉动冲刺  //  18 关 × 3 分钟真 3D 赛博机甲 · JOLT 120HZ CCD & 约束物理"
            : "赛博霓虹雨夜  //  3D PBR · JOLT PHYSICS v5.2 · glTF .GLB SKELETAL ENGINE", W * 0.5f, H * 0.42f, pText);

        // Pulsing Engage Button
        rectStartBtn.set(W * 0.5f - 260 * s, H * 0.56f, W * 0.5f + 260 * s, H * 0.56f + 96 * s);
        int glowA = (int) (175 + 75 * pulse);
        drawAngledBox(c, rectStartBtn.left, rectStartBtn.top, rectStartBtn.width(), rectStartBtn.height(), 20 * s,
            Color.argb(215, 10, 32, 54), Color.argb(glowA, 56, 248, 255), 4f * s);
        pText.setTextSize(38 * s);
        pText.setColor(Color.WHITE);
        c.drawText(isNpd ? "PRESS [A] / 点此冲刺" : "PRESS [A] / 点此开战", rectStartBtn.centerX(), rectStartBtn.centerY() + 13 * s, pText);

        // Bottom Engine & Controls footer
        pText.setTextSize(23 * s);
        pText.setColor(Color.rgb(165, 200, 230));
        c.drawText(isNpd
            ? "[A] 短按轻跳/长按高跳   [R2/Y] 相位破盾   [B] 空中下砸   [L1] 切换3D机位   [X] 浮游存档   [←/→] 切换18关"
            : "[A] 跳跃/二段跳   [X] 三段斩/空中下劈   [B] 冲刺   [L1] 完美弹反   [Y] 过载   [Start] 暂停", W * 0.5f, H * 0.86f, pText);
        pText.setTextSize(21 * s);
        pText.setColor(Color.rgb(110, 155, 195));
        c.drawText(String.format("%s · %s · Jolt v5.2 120Hz CCD · Luau %s · :19877", gpuName, tfLabel, luauMode), W * 0.5f, H * 0.92f, pText);
    }

    private void drawCombatHud(Canvas c, float W, float H, float s, float pulse) {
        boolean isNpd = (title != null && title.contains("Neon Pulse Dash"));
        // 1. Top-Left Panel
        float px = 28 * s, py = 24 * s, pw = 540 * s, ph = 132 * s;
        drawAngledBox(c, px, py, pw, ph, 18 * s, Color.argb(195, 7, 14, 28), Color.argb(225, 34, 211, 238), 2.8f * s);

        float bx = px + (isNpd ? 36 * s : 146 * s);
        if (!isNpd && portraitBmp != null) {
            Rect src = new Rect(0, 0, portraitBmp.getWidth(), portraitBmp.getHeight());
            RectF dst = new RectF(px + 22 * s, py + 14 * s, px + 126 * s, py + 118 * s);
            pFill.setColor(Color.rgb(12, 24, 44));
            c.drawRect(dst, pFill);
            c.drawBitmap(portraitBmp, src, dst, null);
            pStroke.setColor(Color.rgb(56, 248, 255));
            pStroke.setStrokeWidth(2.4f * s);
            c.drawRect(dst, pStroke);
        }

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(26 * s);
        pText.setColor(Color.rgb(224, 245, 255));
        c.drawText(isNpd ? String.format("STAGE %02d / 18", wave) : "KAI-09", bx, py + 38 * s, pText);
        pText.setTextAlign(Paint.Align.RIGHT);
        pText.setColor(isNpd ? Color.rgb(255, 208, 0) : Color.rgb(52, 211, 153));
        c.drawText(isNpd ? (hp + "%") : (hp + " / " + maxHp), px + pw - 32 * s, py + 38 * s, pText);

        // Progress / HP bar
        float barW = pw - (isNpd ? 72 * s : 178 * s);
        pFill.setColor(Color.argb(220, 22, 34, 54));
        c.drawRect(bx, py + 48 * s, bx + barW, py + 74 * s, pFill);
        float hpFrac = Math.max(0f, Math.min(1f, (float) hp / (float) maxHp));
        pFill.setShader(new LinearGradient(bx, 0, bx + barW, 0,
            isNpd ? Color.rgb(0, 245, 255) : Color.rgb(16, 185, 129),
            isNpd ? Color.rgb(255, 208, 0) : Color.rgb(56, 248, 255), Shader.TileMode.CLAMP));
        c.drawRect(bx, py + 48 * s, bx + barW * hpFrac, py + 74 * s, pFill);
        pFill.setShader(null);

        // 3 Gold Shard Slots (NPD) OR 3 Overdrive Energy Cells
        float cellGap = 10 * s;
        float cellW = (barW - cellGap * (maxEnergy - 1)) / maxEnergy;
        for (int i = 0; i < maxEnergy; i++) {
            float cx = bx + i * (cellW + cellGap);
            boolean filled = i < energy;
            if (isNpd) {
                pFill.setColor(filled ? Color.rgb(255, 208, 0) : Color.argb(200, 32, 36, 56));
            } else if (filled && energy >= maxEnergy) {
                pFill.setColor(Color.rgb(56, 248, 255));
            } else if (filled) {
                pFill.setColor(Color.rgb(14, 185, 233));
            } else {
                pFill.setColor(Color.argb(200, 26, 38, 60));
            }
            c.drawRect(cx, py + 86 * s, cx + cellW, py + 110 * s, pFill);
        }
        if (isNpd) {
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(19 * s);
            pText.setColor(Color.rgb(254, 240, 138));
            c.drawText("GOLD BEAT SHARDS " + energy + " / 3", bx + 8 * s, py + 105 * s, pText);
        } else if (energy >= maxEnergy) {
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(19 * s);
            pText.setColor(Color.argb((int) (180 + 75 * pulse), 253, 224, 71));
            c.drawText("[Y] OVERDRIVE READY!", bx, py + 106 * s, pText);
        }

        // 2. Top-Right Combo / Multiplier + Stage + Pause Button
        rectPauseBtn.set(W - 154 * s, 24 * s, W - 28 * s, 82 * s);
        drawAngledBox(c, rectPauseBtn.left, rectPauseBtn.top, rectPauseBtn.width(), rectPauseBtn.height(), 12 * s,
            Color.argb(190, 12, 20, 38), Color.rgb(100, 180, 220), 2.2f * s);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(23 * s);
        pText.setColor(Color.WHITE);
        c.drawText("暂停 II", rectPauseBtn.centerX(), rectPauseBtn.centerY() + 8 * s, pText);

        float rw = 340 * s, rh = 128 * s;
        float rx = W - rw - 170 * s, ry = 24 * s;
        drawAngledBox(c, rx, ry, rw, rh, 18 * s, Color.argb(195, 14, 10, 28),
            isNpd ? Color.argb(225, 255, 208, 0) : Color.argb(225, 236, 72, 153), 2.8f * s);

        String rank = isNpd ? ("x" + Math.max(1, combo)) : (combo >= 20 ? "S" : (combo >= 12 ? "A" : (combo >= 5 ? "B" : "C")));
        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(isNpd ? 68 * s : 82 * s);
        pText.setColor(isNpd ? Color.rgb(255, 208, 0) : (combo >= 20 ? Color.rgb(56, 248, 255) : Color.rgb(244, 114, 182)));
        c.drawText(rank, rx + 26 * s, ry + 88 * s, pText);

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextSize(30 * s);
        pText.setColor(Color.WHITE);
        c.drawText(isNpd ? "OVERDRIVE" : (combo + " HIT"), rx + 128 * s, ry + 56 * s, pText);
        pText.setTextSize(22 * s);
        pText.setColor(isNpd ? Color.rgb(0, 245, 255) : Color.rgb(244, 114, 182));
        c.drawText(isNpd ? ("LV." + String.format("%02d", wave) + " / 18") : ("WAVE " + wave + " / " + totalWaves), rx + 128 * s, ry + 96 * s, pText);

        // Live NPD Powerup & Double-Jump Tactical Status Strip (under Top-Left Card)
        if (isNpd) {
            float sy = py + ph + 12 * s;
            float sx = px;
            // Crystal counter pill
            drawAngledBox(c, sx, sy, 152 * s, 38 * s, 9 * s, Color.argb(185, 8, 22, 38), Color.rgb(0, 245, 255), 2f * s);
            pText.setTextAlign(Paint.Align.CENTER);
            pText.setTextSize(20 * s);
            pText.setColor(Color.rgb(125, 249, 255));
            c.drawText("◆ " + crystals, sx + 76 * s, sy + 26 * s, pText);
            sx += 162 * s;
            // Scheme A Double-Jump Ready pip
            boolean djReady = (airJumps > 0);
            drawAngledBox(c, sx, sy, 158 * s, 38 * s, 9 * s,
                djReady ? Color.argb(195, 26, 36, 18) : Color.argb(145, 18, 22, 32),
                djReady ? Color.rgb(255, 208, 0) : Color.rgb(80, 95, 115), 2f * s);
            pText.setColor(djReady ? Color.rgb(254, 240, 138) : Color.rgb(120, 135, 155));
            c.drawText(djReady ? "2ND JUMP ●" : "2ND JUMP ○", sx + 79 * s, sy + 26 * s, pText);
            sx += 168 * s;
            if (hasShield) {
                drawAngledBox(c, sx, sy, 136 * s, 38 * s, 9 * s, Color.argb(200, 8, 42, 30), Color.rgb(52, 211, 153), 2.2f * s);
                pText.setColor(Color.rgb(110, 255, 195));
                c.drawText("SHIELD ON", sx + 68 * s, sy + 26 * s, pText);
                sx += 146 * s;
            }
            if (magnetSec > 0.05f) {
                drawAngledBox(c, sx, sy, 156 * s, 38 * s, 9 * s, Color.argb(200, 38, 12, 54), Color.rgb(216, 110, 255), 2.2f * s);
                pText.setColor(Color.rgb(240, 180, 255));
                c.drawText(String.format("MAG %.1fs", magnetSec), sx + 78 * s, sy + 26 * s, pText);
            }
        }

        // Optional Telemetry Pill (toggled in Pause menu)
        if (showPerf) {
            drawAngledBox(c, 28 * s, isNpd ? 214 * s : 168 * s, 510 * s, 44 * s, 10 * s, Color.argb(175, 6, 12, 22), Color.rgb(56, 189, 248), 1.6f * s);
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(20 * s);
            pText.setColor(Color.rgb(186, 230, 253));
            c.drawText(String.format("%.0f FPS | GPU %.2f ms | %s | %s", fps, gpuMs, tfLabel, luauMode), 46 * s, (isNpd ? 244 * s : 198 * s), pText);
        }

        // 3. Dynamic Center Banner (Wave intro / Stage / Dash Break / Beat Sync)
        if (banner != null && banner.length() > 0) {
            float bw = Math.min(W * 0.66f, Math.max(460 * s, banner.length() * 24 * s + 90 * s));
            float bx0 = (W - bw) * 0.5f;
            float by0 = 172 * s;
            drawAngledBox(c, bx0, by0, bw, 58 * s, 16 * s, Color.argb(205, 10, 18, 34), Color.rgb(253, 224, 71), 2.5f * s);
            pText.setTextAlign(Paint.Align.CENTER);
            pText.setTextSize(27 * s);
            pText.setColor(Color.rgb(254, 240, 138));
            c.drawText(banner, W * 0.5f, by0 + 39 * s, pText);
        }

        // 3.5 Sample-Accurate Converging Rhythm Beat Bar (Hi-Fi Rush / NecroDancer Groove Indicator!)
        if (isNpd) {
            boolean hasBoss = (bossName != null && bossName.length() > 0 && bossMaxHp > 0f);
            float beatY = hasBoss ? (H - 154 * s) : (H - 86 * s);
            float halfW = 240 * s;
            float cx = W * 0.5f;
            float bp = Math.max(0f, Math.min(1f, beatPhase));
            float kickPulse = (float) Math.exp(-bp * 6.0f);
            boolean hitWindow = (bp <= 0.17f || bp >= 0.83f);

            // Track baseline
            pFill.setColor(Color.argb(140, 12, 26, 46));
            c.drawRect(cx - halfW, beatY - 4 * s, cx + halfW, beatY + 4 * s, pFill);
            // Converging left & right beat ticks traveling toward center diamond on every quarter-note!
            float dist = (1f - bp) * halfW;
            int tickCol = (beatFlash > 0.05f || hitWindow) ? Color.rgb(255, 208, 0) : Color.rgb(0, 245, 255);
            pFill.setColor(tickCol);
            c.drawRect(cx - dist - 5 * s, beatY - 15 * s, cx - dist + 5 * s, beatY + 15 * s, pFill);
            c.drawRect(cx + dist - 5 * s, beatY - 15 * s, cx + dist + 5 * s, beatY + 15 * s, pFill);
            // Secondary upcoming beat ticks (half-offset)
            float dist2 = ((1.5f - bp) % 1f) * halfW;
            pFill.setColor(Color.argb(120, 0, 220, 255));
            c.drawRect(cx - dist2 - 3 * s, beatY - 9 * s, cx - dist2 + 3 * s, beatY + 9 * s, pFill);
            c.drawRect(cx + dist2 - 3 * s, beatY - 9 * s, cx + dist2 + 3 * s, beatY + 9 * s, pFill);
            // Center pulsing beat diamond
            float dr = (14f + kickPulse * 10f + (beatFlash > 0f ? 6f : 0f)) * s;
            tmpPath.reset();
            tmpPath.moveTo(cx, beatY - dr);
            tmpPath.lineTo(cx + dr, beatY);
            tmpPath.lineTo(cx, beatY + dr);
            tmpPath.lineTo(cx - dr, beatY);
            tmpPath.close();
            pFill.setColor(beatFlash > 0.05f ? Color.rgb(255, 224, 60) : (hitWindow ? Color.rgb(255, 208, 0) : Color.rgb(0, 245, 255)));
            c.drawPath(tmpPath, pFill);
            pStroke.setColor(Color.WHITE);
            pStroke.setStrokeWidth(2.2f * s);
            c.drawPath(tmpPath, pStroke);
        }

        // 4. Sculpted Bottom-Center Boss HP Gauge
        if (bossName != null && bossName.length() > 0 && bossMaxHp > 0f) {
            float bw = 920 * s, bh = 104 * s;
            float bx0 = (W - bw) * 0.5f, by0 = H - bh - 28 * s;
            int borderCol = bossPhase >= 2 ? Color.rgb(251, 146, 60) : Color.rgb(244, 63, 94);
            drawAngledBox(c, bx0, by0, bw, bh, 20 * s, Color.argb(215, 16, 8, 22), borderCol, 3.2f * s);

            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(26 * s);
            pText.setColor(Color.rgb(254, 205, 211));
            String bTitle = isNpd ? bossName : (bossName + (bossPhase >= 2 ? "  //  PHASE 2 OVERHEAT" : "  //  PHASE 1"));
            c.drawText(bTitle, bx0 + 36 * s, by0 + 34 * s, pText);

            pText.setTextAlign(Paint.Align.RIGHT);
            pText.setColor(Color.rgb(251, 191, 36));
            c.drawText(isNpd ? String.format("CORE %.0f / %.0f", bossHp, bossMaxHp)
                             : String.format("POSTURE %.0f%%", (bossPosture / bossMaxPosture) * 100f), bx0 + bw - 36 * s, by0 + 34 * s, pText);

            float ibw = bw - 72 * s;
            pFill.setColor(Color.rgb(34, 20, 38));
            c.drawRect(bx0 + 36 * s, by0 + 46 * s, bx0 + 36 * s + ibw, by0 + 70 * s, pFill);
            float bFrac = Math.max(0f, Math.min(1f, bossHp / bossMaxHp));
            pFill.setShader(new LinearGradient(bx0, 0, bx0 + bw, 0, Color.rgb(225, 29, 72), Color.rgb(244, 114, 182), Shader.TileMode.CLAMP));
            c.drawRect(bx0 + 36 * s, by0 + 46 * s, bx0 + 36 * s + ibw * bFrac, by0 + 70 * s, pFill);
            pFill.setShader(null);

            // Golden Posture / Core Shield bar
            float pw2 = ibw * 0.72f;
            float px2 = (W - pw2) * 0.5f;
            pFill.setColor(Color.rgb(34, 26, 20));
            c.drawRect(px2, by0 + 78 * s, px2 + pw2, by0 + 92 * s, pFill);
            float pFrac = isNpd ? bFrac : Math.max(0f, Math.min(1f, bossPosture / bossMaxPosture));
            pFill.setColor(Color.rgb(251, 191, 36));
            c.drawRect(px2, by0 + 78 * s, px2 + pw2 * pFrac, by0 + 92 * s, pFill);
        } else {
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(22 * s);
            pText.setColor(Color.argb(215, 195, 225, 245));
            c.drawText(isNpd
                ? "[A] 轻/高跳·空中二段跳   [R2/Y] 相位破盾(刷二段跳)   [B] 下砸   [L1] 3D机位   [X] 存档   [←/→] 18关"
                : "[A] 跳跃/二段跳   [X] 三段斩/空中下劈   [B] 冲刺   [L1] 完美弹反   [Y] 过载", 34 * s, H - 30 * s, pText);
        }
    }

    private void drawPauseOverlay(Canvas c, float W, float H, float s) {
        pFill.setShader(null);
        pFill.setColor(Color.argb(190, 5, 10, 20));
        c.drawRect(0, 0, W, H, pFill);

        // Left: Tactical Menu
        float mx = W * 0.12f, my = H * 0.16f, mw = 640 * s, mh = 720 * s;
        drawAngledBox(c, mx, my, mw, mh, 24 * s, Color.argb(230, 8, 16, 32), Color.rgb(34, 211, 238), 3f * s);
        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(42 * s);
        pText.setColor(Color.rgb(103, 232, 249));
        c.drawText("PAUSE // 系统菜单", mx + 44 * s, my + 74 * s, pText);

        String[] labels = new String[] {
            "继续战斗  RESUME",
            "重开本关  RESTART STAGE",
            "刷屏率: " + (targetFps == 60 ? "60HZ 省电锁帧" : "120HZ 零拷贝满帧"),
            "性能监控 HUD: " + (showPerf ? "已开启" : "已隐藏"),
            "音频/BGM: " + (muted ? "静音" : "AAudio 开启"),
            "切换卡带  SWITCH CARTRIDGE [R1]"
        };
        for (int i = 0; i < 6; i++) {
            float iy = my + 116 * s + i * 94 * s;
            rectPauseItems[i].set(mx + 38 * s, iy, mx + mw - 38 * s, iy + 76 * s);
            boolean sel = (i == pauseCursor);
            drawAngledBox(c, rectPauseItems[i].left, rectPauseItems[i].top, rectPauseItems[i].width(), rectPauseItems[i].height(),
                14 * s, sel ? Color.argb(230, 14, 72, 106) : Color.argb(190, 14, 24, 44),
                sel ? Color.rgb(56, 248, 255) : Color.argb(130, 56, 130, 170), sel ? 3.2f * s : 1.8f * s);
            pText.setTextSize(28 * s);
            pText.setColor(sel ? Color.WHITE : Color.rgb(185, 215, 235));
            c.drawText((sel ? "▸ " : "  ") + labels[i], rectPauseItems[i].left + 28 * s, rectPauseItems[i].centerY() + 10 * s, pText);
        }

        // Right: AI LIVE-LINK Wi-Fi Hot-Reload Status Card
        float lx = mx + mw + 44 * s, ly = my, lw = 680 * s, lh = 720 * s;
        drawAngledBox(c, lx, ly, lw, lh, 24 * s, Color.argb(230, 12, 14, 34), Color.rgb(236, 72, 153), 3f * s);
        pText.setTextSize(38 * s);
        pText.setColor(Color.rgb(244, 114, 182));
        c.drawText("AI LIVE-LINK // 热重载", lx + 44 * s, ly + 74 * s, pText);

        pText.setTextSize(26 * s);
        pText.setColor(Color.rgb(52, 211, 153));
        c.drawText("● HOT-RELOAD READY (WIFI)", lx + 44 * s, ly + 148 * s, pText);
        pText.setColor(Color.rgb(210, 235, 250));
        c.drawText("监听端口:  TCP :19877 (POST .agpak)", lx + 44 * s, ly + 204 * s, pText);
        c.drawText("已热重载次数:  " + reloads, lx + 44 * s, ly + 254 * s, pText);
        c.drawText("原生图形驱动:  " + gpuName, lx + 44 * s, ly + 334 * s, pText);
        c.drawText("硬件预旋转:  " + tfLabel + " (4x MSAA GMEM)", lx + 44 * s, ly + 384 * s, pText);
        c.drawText("脚本运行时:  Official Luau " + luauMode, lx + 44 * s, ly + 434 * s, pText);
        c.drawText(String.format("实测性能:  %.1f FPS | GPU %.2f ms", fps, gpuMs), lx + 44 * s, ly + 484 * s, pText);

        pText.setTextSize(22 * s);
        pText.setColor(Color.rgb(148, 188, 215));
        c.drawText("在电脑上通过 MCP 推送新 .agpak 到掌机 :19877，", lx + 44 * s, ly + 590 * s, pText);
        c.drawText("无需重装 APK，3 秒内热更新脚本与关卡。", lx + 44 * s, ly + 628 * s, pText);
    }

    private void drawEndOverlay(Canvas c, float W, float H, float s, boolean victory, float pulse) {
        pFill.setShader(null);
        pFill.setColor(Color.argb(200, 6, 10, 22));
        c.drawRect(0, 0, W, H, pFill);

        float cw = 980 * s, ch = 640 * s;
        float cx = (W - cw) * 0.5f, cy = (H - ch) * 0.5f;
        int accent = victory ? Color.rgb(56, 248, 255) : Color.rgb(244, 63, 94);
        drawAngledBox(c, cx, cy, cw, ch, 26 * s, Color.argb(235, 8, 15, 30), accent, 3.5f * s);

        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(78 * s);
        pText.setColor(accent);
        c.drawText(victory ? ("STAGE CLEAR  //  RANK " + computeRank()) : "SYSTEM OFFLINE", W * 0.5f, cy + 125 * s, pText);

        if (portraitBmp != null) {
            Rect src = new Rect(0, 0, portraitBmp.getWidth(), portraitBmp.getHeight());
            RectF dst = new RectF(cx + 80 * s, cy + 180 * s, cx + 320 * s, cy + 420 * s);
            c.drawBitmap(portraitBmp, src, dst, null);
            pStroke.setColor(accent); pStroke.setStrokeWidth(3f * s); c.drawRect(dst, pStroke);
        }

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(34 * s);
        pText.setColor(Color.rgb(225, 245, 255));
        float sx = cx + 380 * s;
        c.drawText("CLEAR TIME        " + formatTime(clearTime), sx, cy + 235 * s, pText);
        c.drawText("MAX COMBO         " + maxCombo + "x", sx, cy + 305 * s, pText);
        c.drawText("PERFECT PARRIES   " + parries, sx, cy + 375 * s, pText);

        rectReplayBtn.set(W * 0.5f - 250 * s, cy + ch - 132 * s, W * 0.5f + 250 * s, cy + ch - 44 * s);
        drawAngledBox(c, rectReplayBtn.left, rectReplayBtn.top, rectReplayBtn.width(), rectReplayBtn.height(), 18 * s,
            Color.argb(220, 12, 42, 68), Color.argb((int) (180 + 75 * pulse), 56, 248, 255), 3.2f * s);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(34 * s);
        pText.setColor(Color.WHITE);
        c.drawText("[A] 再来一局 / PLAY AGAIN", rectReplayBtn.centerX(), rectReplayBtn.centerY() + 12 * s, pText);
    }
}
