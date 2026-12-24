package com.adrenoforge.launcher;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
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
    public float dashPct = 0f, dashReady = 1f, boostFlash = 0f;
    public int speedKmh = 118;
    public int crystals = 0, airJumps = 1;
    public int hearts = 3, maxHearts = 3, skinId = 0;
    public boolean kidsMode = true;
    public String skinName = "草莓猫耳车";
    public String stageName = "第1关 · 棉花糖晴空赛道";
    public boolean hasShield = false;
    public boolean showPerf = false;
    public boolean muted = false;
    public int pauseCursor = 0;

    // Hit-test rectangles for touch interaction
    public final RectF rectStartBtn = new RectF();
    public final RectF rectPauseBtn = new RectF();
    public final RectF rectSwitchBtn = new RectF();
    public final RectF rectSkinBtn = new RectF();
    public final RectF rectKidsBtn = new RectF();
    public final RectF rectBoostBtn = new RectF();
    public final RectF[] rectPauseItems = new RectF[] {
        new RectF(), new RectF(), new RectF(), new RectF(), new RectF(), new RectF()
    };
    public final RectF rectReplayBtn = new RectF();
    public final RectF rectNextLevelBtn = new RectF();

    // Nintendo Candy-Toon Palette
    private static final int CANDY_INK       = Color.rgb(30, 27, 75);    // #1E1B4B deep cartoon indigo
    private static final int CANDY_SHADOW    = Color.argb(220, 30, 27, 75);
    private static final int CREAM_TOP       = Color.rgb(255, 254, 248);
    private static final int CREAM_BOT       = Color.rgb(244, 237, 222);
    private static final int MANGO_TOP       = Color.rgb(255, 228, 72);
    private static final int MANGO_BOT       = Color.rgb(255, 162, 24);
    private static final int CORAL_TOP       = Color.rgb(255, 122, 152);
    private static final int CORAL_BOT       = Color.rgb(236, 58, 102);
    private static final int MINT_TOP        = Color.rgb(72, 242, 174);
    private static final int MINT_BOT        = Color.rgb(16, 185, 129);
    private static final int SKY_TOP         = Color.rgb(78, 218, 255);
    private static final int SKY_BOT         = Color.rgb(24, 152, 244);
    private static final int BERRY_TOP       = Color.rgb(190, 128, 255);
    private static final int BERRY_BOT       = Color.rgb(138, 68, 236);

    private Bitmap portraitBmp;
    private final Paint pFill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pStroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pText = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pTextStroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path tmpPath = new Path();
    private final RectF tmpRect = new RectF();
    private final RectF tmpShine = new RectF();
    private final Typeface tfCandyBold;
    private final Typeface tfCandyTitle;
    private long startMs = System.currentTimeMillis();

    public HudOverlayView(Context ctx) {
        super(ctx);
        pStroke.setStyle(Paint.Style.STROKE);
        pStroke.setStrokeJoin(Paint.Join.ROUND);
        pStroke.setStrokeCap(Paint.Cap.ROUND);
        pTextStroke.setStyle(Paint.Style.STROKE);
        pTextStroke.setStrokeJoin(Paint.Join.ROUND);
        pTextStroke.setStrokeCap(Paint.Cap.ROUND);
        tfCandyBold = Typeface.create("sans-serif-black", Typeface.BOLD);
        tfCandyTitle = Typeface.create("sans-serif-black", Typeface.BOLD_ITALIC);
        try {
            InputStream is = ctx.getAssets().open("ui/kai09_portrait.png");
            portraitBmp = BitmapFactory.decodeStream(is);
            is.close();
        } catch (Throwable ignored) {}
    }

    public boolean isNpdMode() {
        return title != null && title.contains("Neon Pulse Dash");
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
        dashPct = (float) j.optDouble("dash_pct", 0.0);
        dashReady = (float) j.optDouble("dash_ready", 1.0);
        speedKmh = j.optInt("speed_kmh", speedKmh);
        boostFlash = (float) j.optDouble("boost_flash", 0.0);
        crystals = j.optInt("crystals", crystals);
        airJumps = j.optInt("air_jumps", 1);
        hasShield = (j.optInt("has_shield", 0) != 0);
        magnetSec = (float) j.optDouble("magnet_sec", 0.0);
        hearts = j.optInt("hearts", hearts);
        maxHearts = Math.max(1, j.optInt("max_hearts", maxHearts));
        kidsMode = (j.optInt("kids_mode", 1) != 0);
        skinId = j.optInt("skin_id", skinId);
        skinName = j.optString("skin_name", skinName);
        stageName = j.optString("stage_name", stageName);
        invalidate();
    }

    // =========================================================================
    // NINTENDO CANDY-TOON VECTOR DRAWING PRIMITIVES
    // =========================================================================

    private void drawCandyPill(Canvas c, float l, float t, float r, float b, float radius,
                               int topCol, int botCol, float strokeW, float shadowOff) {
        if (shadowOff > 0.5f) {
            tmpRect.set(l + shadowOff * 0.55f, t + shadowOff, r + shadowOff * 0.55f, b + shadowOff);
            pFill.setShader(null);
            pFill.setColor(CANDY_SHADOW);
            c.drawRoundRect(tmpRect, radius, radius, pFill);
        }
        tmpRect.set(l, t, r, b);
        pFill.setShader(new LinearGradient(0, t, 0, b, topCol, botCol, Shader.TileMode.CLAMP));
        c.drawRoundRect(tmpRect, radius, radius, pFill);
        pFill.setShader(null);

        // Glossy jelly-candy upper highlight strip
        float inset = Math.max(strokeW * 0.85f, 4f);
        float shineH = Math.max(4f, (b - t) * 0.34f);
        if (r - l > inset * 2.5f && b - t > inset * 2.5f) {
            tmpShine.set(l + inset * 1.3f, t + inset * 0.85f, r - inset * 1.3f, t + inset * 0.85f + shineH);
            pFill.setColor(Color.argb(105, 255, 255, 255));
            float sr = Math.min(radius * 0.65f, shineH * 0.5f);
            c.drawRoundRect(tmpShine, sr, sr, pFill);
        }

        if (strokeW > 0f) {
            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(strokeW);
            c.drawRoundRect(tmpRect, radius, radius, pStroke);
        }
    }

    private void drawCandyCircle(Canvas c, float cx, float cy, float rad,
                                 int topCol, int botCol, float strokeW, float shadowOff) {
        if (shadowOff > 0.5f) {
            pFill.setShader(null);
            pFill.setColor(CANDY_SHADOW);
            c.drawCircle(cx + shadowOff * 0.5f, cy + shadowOff, rad, pFill);
        }
        pFill.setShader(new LinearGradient(cx, cy - rad, cx, cy + rad, topCol, botCol, Shader.TileMode.CLAMP));
        c.drawCircle(cx, cy, rad, pFill);
        pFill.setShader(null);

        // Cute top-left glossy highlight oval
        c.save();
        c.rotate(-28f, cx - rad * 0.28f, cy - rad * 0.34f);
        tmpShine.set(cx - rad * 0.58f, cy - rad * 0.50f, cx + rad * 0.02f, cy - rad * 0.16f);
        pFill.setColor(Color.argb(125, 255, 255, 255));
        c.drawOval(tmpShine, pFill);
        c.restore();

        if (strokeW > 0f) {
            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(strokeW);
            c.drawCircle(cx, cy, rad, pStroke);
        }
    }

    private void drawOutlinedText(Canvas c, String text, float x, float y, float size,
                                  Typeface tf, Paint.Align align,
                                  int fillCol, int strokeCol, float strokeW, float shadowOff) {
        pText.setTypeface(tf);
        pText.setTextAlign(align);
        pText.setTextSize(size);
        pTextStroke.setTypeface(tf);
        pTextStroke.setTextAlign(align);
        pTextStroke.setTextSize(size);
        pTextStroke.setStrokeWidth(strokeW);

        if (shadowOff > 0.5f) {
            pTextStroke.setColor(CANDY_SHADOW);
            c.drawText(text, x + shadowOff * 0.55f, y + shadowOff, pTextStroke);
            pText.setShader(null);
            pText.setColor(CANDY_SHADOW);
            c.drawText(text, x + shadowOff * 0.55f, y + shadowOff, pText);
        }
        pTextStroke.setColor(strokeCol);
        c.drawText(text, x, y, pTextStroke);
        pText.setShader(null);
        pText.setColor(fillCol);
        c.drawText(text, x, y, pText);
    }

    private void drawOutlinedGradientText(Canvas c, String text, float x, float y, float size,
                                          Typeface tf, Paint.Align align,
                                          int topCol, int botCol, int strokeCol,
                                          float strokeW, float shadowOff) {
        pText.setTypeface(tf);
        pText.setTextAlign(align);
        pText.setTextSize(size);
        pTextStroke.setTypeface(tf);
        pTextStroke.setTextAlign(align);
        pTextStroke.setTextSize(size);

        if (shadowOff > 0.5f) {
            pTextStroke.setStrokeWidth(strokeW * 1.15f);
            pTextStroke.setColor(CANDY_INK);
            c.drawText(text, x + shadowOff * 0.5f, y + shadowOff, pTextStroke);
            pText.setShader(null);
            pText.setColor(CANDY_INK);
            c.drawText(text, x + shadowOff * 0.5f, y + shadowOff, pText);
        }
        // Outer dark-indigo comic ink border
        pTextStroke.setStrokeWidth(strokeW);
        pTextStroke.setColor(strokeCol);
        c.drawText(text, x, y, pTextStroke);
        // Inner crisp white sticker rim
        pTextStroke.setStrokeWidth(strokeW * 0.42f);
        pTextStroke.setColor(Color.WHITE);
        c.drawText(text, x, y, pTextStroke);
        // Candy vertical gradient fill
        pText.setShader(new LinearGradient(0, y - size * 0.85f, 0, y + size * 0.12f, topCol, botCol, Shader.TileMode.CLAMP));
        c.drawText(text, x, y, pText);
        pText.setShader(null);
    }

    private void drawStarIcon(Canvas c, float cx, float cy, float r, boolean filled, float s) {
        tmpPath.reset();
        float inner = r * 0.48f;
        for (int i = 0; i < 10; i++) {
            double ang = Math.toRadians(-90.0 + i * 36.0);
            float rad = (i % 2 == 0) ? r : inner;
            float px = cx + (float) Math.cos(ang) * rad;
            float py = cy + (float) Math.sin(ang) * rad;
            if (i == 0) tmpPath.moveTo(px, py); else tmpPath.lineTo(px, py);
        }
        tmpPath.close();

        if (filled) {
            c.save();
            c.translate(2f * s, 3.5f * s);
            pFill.setShader(null);
            pFill.setColor(CANDY_SHADOW);
            c.drawPath(tmpPath, pFill);
            c.restore();

            pFill.setShader(new LinearGradient(cx, cy - r, cx, cy + r, MANGO_TOP, MANGO_BOT, Shader.TileMode.CLAMP));
            c.drawPath(tmpPath, pFill);
            pFill.setShader(null);

            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(3.2f * s);
            c.drawPath(tmpPath, pStroke);

            // Cute white star highlight dot
            pFill.setColor(Color.argb(215, 255, 255, 255));
            c.drawCircle(cx - r * 0.22f, cy - r * 0.22f, r * 0.17f, pFill);
        } else {
            pFill.setShader(null);
            pFill.setColor(Color.rgb(220, 214, 232));
            c.drawPath(tmpPath, pFill);
            pStroke.setColor(Color.rgb(148, 140, 178));
            pStroke.setStrokeWidth(2.6f * s);
            c.drawPath(tmpPath, pStroke);
        }
    }

    private void drawSparkle4(Canvas c, float cx, float cy, float r, int col, float s) {
        tmpPath.reset();
        float w = r * 0.26f;
        tmpPath.moveTo(cx, cy - r);
        tmpPath.quadTo(cx + w * 0.4f, cy - w * 0.4f, cx + r, cy);
        tmpPath.quadTo(cx + w * 0.4f, cy + w * 0.4f, cx, cy + r);
        tmpPath.quadTo(cx - w * 0.4f, cy + w * 0.4f, cx - r, cy);
        tmpPath.quadTo(cx - w * 0.4f, cy - w * 0.4f, cx, cy - r);
        tmpPath.close();
        pFill.setShader(null);
        pFill.setColor(col);
        c.drawPath(tmpPath, pFill);
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(2.0f * s);
        c.drawPath(tmpPath, pStroke);
    }

    private void drawGemIcon(Canvas c, float cx, float cy, float r, float s) {
        tmpPath.reset();
        tmpPath.moveTo(cx, cy - r);
        tmpPath.lineTo(cx + r * 0.78f, cy - r * 0.12f);
        tmpPath.lineTo(cx, cy + r);
        tmpPath.lineTo(cx - r * 0.78f, cy - r * 0.12f);
        tmpPath.close();
        pFill.setShader(new LinearGradient(cx - r, cy - r, cx + r, cy + r, Color.rgb(135, 245, 255), SKY_BOT, Shader.TileMode.CLAMP));
        c.drawPath(tmpPath, pFill);
        pFill.setShader(null);
        // White top-left facet
        tmpPath.reset();
        tmpPath.moveTo(cx, cy - r);
        tmpPath.lineTo(cx - r * 0.78f, cy - r * 0.12f);
        tmpPath.lineTo(cx, cy - r * 0.12f);
        tmpPath.close();
        pFill.setColor(Color.argb(175, 255, 255, 255));
        c.drawPath(tmpPath, pFill);
        // Outer outline
        tmpPath.reset();
        tmpPath.moveTo(cx, cy - r);
        tmpPath.lineTo(cx + r * 0.78f, cy - r * 0.12f);
        tmpPath.lineTo(cx, cy + r);
        tmpPath.lineTo(cx - r * 0.78f, cy - r * 0.12f);
        tmpPath.close();
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(2.8f * s);
        c.drawPath(tmpPath, pStroke);
    }

    private void drawShieldIcon(Canvas c, float cx, float cy, float r, float s) {
        tmpPath.reset();
        tmpPath.moveTo(cx, cy - r);
        tmpPath.lineTo(cx + r * 0.85f, cy - r * 0.62f);
        tmpPath.quadTo(cx + r * 0.82f, cy + r * 0.42f, cx, cy + r);
        tmpPath.quadTo(cx - r * 0.82f, cy + r * 0.42f, cx - r * 0.85f, cy - r * 0.62f);
        tmpPath.close();
        pFill.setShader(new LinearGradient(cx, cy - r, cx, cy + r, MINT_TOP, MINT_BOT, Shader.TileMode.CLAMP));
        c.drawPath(tmpPath, pFill);
        pFill.setShader(null);
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(2.8f * s);
        c.drawPath(tmpPath, pStroke);
        // Cute inner white gleam
        pFill.setColor(Color.argb(190, 255, 255, 255));
        c.drawCircle(cx - r * 0.24f, cy - r * 0.28f, r * 0.22f, pFill);
    }

    private void drawMagnetIcon(Canvas c, float cx, float cy, float r, float s) {
        // U-shaped red cartoon horseshoe magnet with silver tips
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(r * 0.72f);
        tmpRect.set(cx - r * 0.56f, cy - r * 0.56f, cx + r * 0.56f, cy + r * 0.66f);
        c.drawArc(tmpRect, 0f, 180f, false, pStroke);
        c.drawLine(cx - r * 0.56f, cy - r * 0.55f, cx - r * 0.56f, cy + r * 0.08f, pStroke);
        c.drawLine(cx + r * 0.56f, cy - r * 0.55f, cx + r * 0.56f, cy + r * 0.08f, pStroke);

        pStroke.setColor(CORAL_BOT);
        pStroke.setStrokeWidth(r * 0.42f);
        c.drawArc(tmpRect, 0f, 180f, false, pStroke);
        c.drawLine(cx - r * 0.56f, cy - r * 0.20f, cx - r * 0.56f, cy + r * 0.08f, pStroke);
        c.drawLine(cx + r * 0.56f, cy - r * 0.20f, cx + r * 0.56f, cy + r * 0.08f, pStroke);

        pStroke.setColor(Color.rgb(235, 245, 255));
        c.drawLine(cx - r * 0.56f, cy - r * 0.55f, cx - r * 0.56f, cy - r * 0.26f, pStroke);
        c.drawLine(cx + r * 0.56f, cy - r * 0.55f, cx + r * 0.56f, cy - r * 0.26f, pStroke);
    }

    private void drawCrownIcon(Canvas c, float cx, float cy, float r, float s) {
        tmpPath.reset();
        tmpPath.moveTo(cx - r * 0.92f, cy + r * 0.62f);
        tmpPath.lineTo(cx - r * 1.05f, cy - r * 0.45f);
        tmpPath.lineTo(cx - r * 0.44f, cy + r * 0.05f);
        tmpPath.lineTo(cx, cy - r * 0.82f);
        tmpPath.lineTo(cx + r * 0.44f, cy + r * 0.05f);
        tmpPath.lineTo(cx + r * 1.05f, cy - r * 0.45f);
        tmpPath.lineTo(cx + r * 0.92f, cy + r * 0.62f);
        tmpPath.close();

        pFill.setShader(new LinearGradient(cx, cy - r, cx, cy + r, MANGO_TOP, MANGO_BOT, Shader.TileMode.CLAMP));
        c.drawPath(tmpPath, pFill);
        pFill.setShader(null);
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(3.0f * s);
        c.drawPath(tmpPath, pStroke);

        // Center coral jewel
        pFill.setColor(CORAL_BOT);
        c.drawCircle(cx, cy + r * 0.24f, r * 0.20f, pFill);
        pFill.setColor(SKY_TOP);
        c.drawCircle(cx - r * 0.52f, cy + r * 0.28f, r * 0.14f, pFill);
        c.drawCircle(cx + r * 0.52f, cy + r * 0.28f, r * 0.14f, pFill);
    }

    private void drawHeartIcon(Canvas c, float cx, float cy, float r, boolean filled, float s) {
        tmpPath.reset();
        tmpPath.moveTo(cx, cy + r * 0.92f);
        tmpPath.cubicTo(cx - r * 1.18f, cy + r * 0.25f, cx - r * 1.12f, cy - r * 0.88f, cx, cy - r * 0.28f);
        tmpPath.cubicTo(cx + r * 1.12f, cy - r * 0.88f, cx + r * 1.18f, cy + r * 0.25f, cx, cy + r * 0.92f);
        tmpPath.close();

        if (filled) {
            c.save();
            c.translate(1.8f * s, 3.0f * s);
            pFill.setShader(null);
            pFill.setColor(CANDY_SHADOW);
            c.drawPath(tmpPath, pFill);
            c.restore();

            pFill.setShader(new LinearGradient(cx, cy - r, cx, cy + r, Color.rgb(255, 110, 148), Color.rgb(235, 38, 86), Shader.TileMode.CLAMP));
            c.drawPath(tmpPath, pFill);
            pFill.setShader(null);

            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(3.0f * s);
            c.drawPath(tmpPath, pStroke);

            // Cute white heart gloss dot
            pFill.setColor(Color.argb(220, 255, 255, 255));
            c.drawCircle(cx - r * 0.34f, cy - r * 0.24f, r * 0.17f, pFill);
        } else {
            pFill.setShader(null);
            pFill.setColor(Color.rgb(224, 218, 232));
            c.drawPath(tmpPath, pFill);
            pStroke.setColor(Color.rgb(154, 146, 178));
            pStroke.setStrokeWidth(2.6f * s);
            c.drawPath(tmpPath, pStroke);
        }
    }

    private float drawSwitchControlItem(Canvas c, float x, float cy, String btnLabel,
                                        int topCol, int botCol, String desc, float s) {
        float rad = 17.5f * s;
        drawCandyCircle(c, x + rad, cy, rad, topCol, botCol, 2.8f * s, 2.2f * s);
        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(btnLabel.length() > 1 ? 15.5f * s : 19f * s);
        pText.setColor(Color.WHITE);
        c.drawText(btnLabel, x + rad, cy + 6.5f * s, pText);

        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(20f * s);
        pText.setColor(CANDY_INK);
        c.drawText(desc, x + rad * 2f + 8f * s, cy + 7f * s, pText);
        float tw = pText.measureText(desc);
        return rad * 2f + 8f * s + tw + 24f * s;
    }

    private void drawCandyControlStrip(Canvas c, float W, float cy, boolean isTitle, float s) {
        String[][] items = isTitle ? new String[][] {
            {"A", "开始/跳跃"},
            {"Y", "换赛车造型"},
            {"X", "宝宝/挑战模式"},
            {"L1", "赛车视角"},
            {"◀▶", "选18关"}
        } : new String[][] {
            {"A", "轻/高跳·二段跳"},
            {"R2", "彩虹加速"},
            {"B", "空中下砸"},
            {"L1", "赛车视角"},
            {"X", "存盘旗"},
            {"◀▶", "切18关"}
        };
        int[] topCols = isTitle
            ? new int[] { MINT_TOP, BERRY_TOP, CORAL_TOP, SKY_TOP, MANGO_TOP }
            : new int[] { MINT_TOP, MANGO_TOP, CORAL_TOP, BERRY_TOP, SKY_TOP, Color.rgb(120, 145, 255) };
        int[] botCols = isTitle
            ? new int[] { MINT_BOT, BERRY_BOT, CORAL_BOT, SKY_BOT, MANGO_BOT }
            : new int[] { MINT_BOT, MANGO_BOT, CORAL_BOT, BERRY_BOT, SKY_BOT, Color.rgb(75, 95, 225) };

        pText.setTypeface(tfCandyBold);
        pText.setTextSize(20f * s);
        float totalW = 28f * s;
        for (int i = 0; i < items.length; i++) {
            totalW += 35f * s + 8f * s + pText.measureText(items[i][1]) + (i == items.length - 1 ? 10f * s : 24f * s);
        }
        float left = (W - totalW) * 0.5f;
        float h = 50f * s;
        drawCandyPill(c, left, cy - h * 0.5f, left + totalW, cy + h * 0.5f, h * 0.5f,
            Color.argb(238, 255, 253, 245), Color.argb(238, 242, 236, 222), 3.4f * s, 4.5f * s);

        float curX = left + 18f * s;
        for (int i = 0; i < items.length; i++) {
            curX += drawSwitchControlItem(c, curX, cy, items[i][0], topCols[i], botCols[i], items[i][1], s);
        }
    }

    // =========================================================================
    // LEGACY CYBERPUNK PRIMITIVE (PRESERVED FOR OTHER 3 CARTRIDGES)
    // =========================================================================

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
        final float tSec = (System.currentTimeMillis() - startMs) * 0.001f;
        final float pulse = 0.5f + 0.5f * (float) Math.sin(tSec * 5.0);
        final boolean isNpd = isNpdMode();

        if ("TITLE".equals(mode)) {
            if (isNpd) drawCandyTitleScreen(c, W, H, s, tSec);
            else drawTitleScreen(c, W, H, s, pulse);
        } else if ("PAUSED".equals(mode)) {
            if (isNpd) {
                drawCandyCombatHud(c, W, H, s, tSec);
                drawCandyPauseOverlay(c, W, H, s);
            } else {
                drawCombatHud(c, W, H, s, pulse);
                drawPauseOverlay(c, W, H, s);
            }
        } else if ("VICTORY".equals(mode) || "DEFEAT".equals(mode)) {
            if (isNpd) {
                drawCandyCombatHud(c, W, H, s, tSec);
                drawCandyEndOverlay(c, W, H, s, "VICTORY".equals(mode), tSec);
            } else {
                drawCombatHud(c, W, H, s, pulse);
                drawEndOverlay(c, W, H, s, "VICTORY".equals(mode), pulse);
            }
        } else {
            if (isNpd) drawCandyCombatHud(c, W, H, s, tSec);
            else drawCombatHud(c, W, H, s, pulse);
        }
    }

    // =========================================================================
    // NINTENDO CANDY-TOON TITLE SCREEN (100% CHINESE MARIO-KART DRESS-UP HUB!)
    // =========================================================================

    private void drawCandyTitleScreen(Canvas c, float W, float H, float s, float tSec) {
        // Airy sunny sky mist at very bottom only — keep bright sky & 3D Mochi-Kart crystal clear!
        pFill.setShader(new LinearGradient(0, H * 0.72f, 0, H,
            Color.argb(0, 255, 252, 240), Color.argb(115, 255, 248, 228), Shader.TileMode.CLAMP));
        c.drawRect(0, H * 0.72f, W, H, pFill);
        pFill.setShader(null);

        // Top-Left Cute Glossy Badge
        drawCandyPill(c, 32 * s, 26 * s, 398 * s, 86 * s, 30 * s, SKY_TOP, SKY_BOT, 4.2f * s, 5.5f * s);
        drawStarIcon(c, 68 * s, 56 * s, 17 * s, true, s);
        drawOutlinedText(c, "糖果赛车引擎 · 120帧", 98 * s, 66 * s, 25 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.5f * s, 2f * s);

        // Top-Right Switch Cartridge Pill
        rectSwitchBtn.set(W - 318 * s, 26 * s, W - 32 * s, 86 * s);
        drawCandyPill(c, rectSwitchBtn.left, rectSwitchBtn.top, rectSwitchBtn.right, rectSwitchBtn.bottom,
            30 * s, CORAL_TOP, CORAL_BOT, 4.2f * s, 5.5f * s);
        drawCandyCircle(c, rectSwitchBtn.left + 36 * s, rectSwitchBtn.centerY(), 20 * s, MANGO_TOP, MANGO_BOT, 3f * s, 2f * s);
        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(17 * s);
        pText.setColor(CANDY_INK);
        c.drawText("R1", rectSwitchBtn.left + 36 * s, rectSwitchBtn.centerY() + 6.5f * s, pText);
        drawOutlinedText(c, "切换卡带", rectSwitchBtn.centerX() + 24 * s, rectSwitchBtn.centerY() + 10 * s, 27 * s,
            tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 5.5f * s, 2f * s);

        // Giant Playful Tilted 100% Chinese Mario-Kart Logo!
        float logoBob = (float) Math.sin(tSec * 3.2) * 5.5f * s;
        float logoY = H * 0.245f + logoBob;

        c.save();
        c.rotate(-2.8f, W * 0.5f, logoY);
        drawOutlinedGradientText(c, "麻薯糖果赛车！", W * 0.5f, logoY, 118 * s,
            tfCandyTitle, Paint.Align.CENTER, MANGO_TOP, Color.rgb(255, 108, 128),
            CANDY_INK, 19 * s, 10 * s);
        c.restore();

        // Twinkling cartoon sparkles around Logo
        float sp1 = 0.85f + 0.25f * (float) Math.sin(tSec * 5.2);
        float sp2 = 0.85f + 0.25f * (float) Math.cos(tSec * 4.5);
        drawSparkle4(c, W * 0.5f - 445 * s, logoY - 58 * s, 26 * s * sp1, MANGO_TOP, s);
        drawSparkle4(c, W * 0.5f + 445 * s, logoY - 46 * s, 24 * s * sp2, Color.WHITE, s);
        drawSparkle4(c, W * 0.5f - 410 * s, logoY + 26 * s, 18 * s * sp2, MINT_TOP, s);
        drawSparkle4(c, W * 0.5f + 415 * s, logoY + 22 * s, 22 * s * sp1, SKY_TOP, s);

        // Cream Subtitle Ribbon Pill (shows current selected stage!)
        String subTxt = stageName + "  ·  18 关 3D 糖果大冒险";
        pText.setTypeface(tfCandyBold);
        pText.setTextSize(24 * s);
        float subW = Math.max(700 * s, pText.measureText(subTxt) + 90 * s);
        float subH = 50 * s;
        float subY = H * 0.315f;
        drawCandyPill(c, (W - subW) * 0.5f, subY, (W + subW) * 0.5f, subY + subH, 25 * s,
            CREAM_TOP, CREAM_BOT, 4.0f * s, 5.5f * s);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setColor(CANDY_INK);
        c.drawText(subTxt, W * 0.5f, subY + 34 * s, pText);

        // LIVE DRESS-UP (Y) & KIDS MODE (X) PILLS ROW (sits cleanly above Mochi-Kart!)
        float rowY = H * 0.415f;
        float pillH = 68 * s;
        float skinW = 390 * s;
        float kidsW = 390 * s;
        float gap = 28 * s;
        float rowL = W * 0.5f - (skinW + kidsW + gap) * 0.5f;

        // Left: Live 3D Mario-Kart Dress-Up Button!
        rectSkinBtn.set(rowL, rowY, rowL + skinW, rowY + pillH);
        drawCandyPill(c, rectSkinBtn.left, rectSkinBtn.top, rectSkinBtn.right, rectSkinBtn.bottom,
            34 * s, BERRY_TOP, BERRY_BOT, 4.4f * s, 6.0f * s);
        drawCandyCircle(c, rectSkinBtn.left + 38 * s, rectSkinBtn.centerY(), 21 * s, MANGO_TOP, MANGO_BOT, 3.2f * s, 2f * s);
        drawOutlinedText(c, "Y", rectSkinBtn.left + 38 * s, rectSkinBtn.centerY() + 8 * s, 23 * s,
            tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 4.5f * s, 1f * s);
        drawOutlinedText(c, "换装：" + skinName, rectSkinBtn.left + 72 * s, rectSkinBtn.centerY() + 10 * s, 26 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.5f * s, 2f * s);

        // Right: Kids Candy Mode (3 Hearts) vs Challenge Mode Toggle!
        rectKidsBtn.set(rowL + skinW + gap, rowY, rowL + skinW + gap + kidsW, rowY + pillH);
        drawCandyPill(c, rectKidsBtn.left, rectKidsBtn.top, rectKidsBtn.right, rectKidsBtn.bottom,
            34 * s,
            kidsMode ? CORAL_TOP : MANGO_TOP,
            kidsMode ? CORAL_BOT : MANGO_BOT, 4.4f * s, 6.0f * s);
        drawCandyCircle(c, rectKidsBtn.left + 38 * s, rectKidsBtn.centerY(), 21 * s, SKY_TOP, SKY_BOT, 3.2f * s, 2f * s);
        drawOutlinedText(c, "X", rectKidsBtn.left + 38 * s, rectKidsBtn.centerY() + 8 * s, 23 * s,
            tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 4.5f * s, 1f * s);
        if (kidsMode) {
            drawHeartIcon(c, rectKidsBtn.right - 38 * s, rectKidsBtn.centerY(), 15 * s, true, s);
        }
        drawOutlinedText(c, kidsMode ? "宝宝模式 · 3颗心" : "挑战模式 · 全速",
            rectKidsBtn.left + 72 * s, rectKidsBtn.centerY() + 10 * s, 26 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.5f * s, 2f * s);

        // Giant Bouncy Q-弹 Start Pill positioned slightly right so Mochi-Kart shines 100% unobstructed on left!
        float bx = W * 0.56f, by = H * 0.675f;
        float bw = 460 * s, bh = 102 * s;
        rectStartBtn.set(bx - bw * 0.5f, by - bh * 0.5f, bx + bw * 0.5f, by + bh * 0.5f);
        float sx = 1.0f + 0.028f * (float) Math.sin(tSec * 5.0);
        float sy = 1.0f - 0.022f * (float) Math.sin(tSec * 5.0);
        c.save();
        c.scale(sx, sy, bx, by);
        drawCandyPill(c, rectStartBtn.left, rectStartBtn.top, rectStartBtn.right, rectStartBtn.bottom,
            51 * s, MINT_TOP, MINT_BOT, 5.5f * s, 8.5f * s);
        drawCandyCircle(c, rectStartBtn.left + 58 * s, by, 31 * s, MANGO_TOP, MANGO_BOT, 4.2f * s, 3.5f * s);
        drawOutlinedText(c, "A", rectStartBtn.left + 58 * s, by + 12 * s, 35 * s,
            tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 6.5f * s, 1.5f * s);
        drawOutlinedText(c, "开始赛跑！", bx + 28 * s, by + 16 * s, 46 * s,
            tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 8.5f * s, 3.5f * s);
        c.restore();

        // Bottom Colorful Switch Control Strip (100% Chinese!)
        drawCandyControlStrip(c, W, H * 0.855f, true, s);

        // Subtle hardware footer pill
        String hwText = String.format("%s · 120Hz 糖果卡通引擎 · 点击屏幕也能跳跃！", gpuName);
        pText.setTypeface(tfCandyBold);
        pText.setTextSize(18 * s);
        float hwW = pText.measureText(hwText) + 46 * s;
        drawCandyPill(c, (W - hwW) * 0.5f, H * 0.915f, (W + hwW) * 0.5f, H * 0.915f + 36 * s, 18 * s,
            Color.argb(195, 30, 27, 75), Color.argb(215, 44, 38, 102), 2.5f * s, 0f);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setColor(Color.rgb(225, 240, 255));
        c.drawText(hwText, W * 0.5f, H * 0.915f + 24.5f * s, pText);
    }

    // =========================================================================
    // NINTENDO CANDY-TOON IN-GAME HUD (100% CHINESE + SUPER NITRO SPEED-LINES!)
    // =========================================================================

    private void drawCandyBoostSpeedLines(Canvas c, float W, float H, float s, float tSec) {
        float b = Math.max(0f, Math.min(1f, dashPct));
        if (b <= 0.02f && boostFlash <= 0.01f) return;

        float vpx = W * 0.46f;
        float vpy = H * 0.54f;
        float maxR = (float) Math.hypot(W * 0.64f, H * 0.64f);

        // 1. High-Contrast Mario-Kart Nitro Edge Vignette Glow around screen perimeter!
        if (b > 0.02f) {
            int aEdge = (int) (165 * b);
            int aMid = (int) (55 * b);
            float hueWave = (float) (0.5 + 0.5 * Math.sin(tSec * 16.0));
            int edgeCol = Color.argb(aEdge,
                (int) (255 * (0.45f + 0.55f * hueWave)),
                (int) (120 + 115 * (1f - hueWave)),
                (int) (45 + 210 * (1f - hueWave)));
            pFill.setShader(new RadialGradient(vpx, vpy, maxR,
                new int[] { Color.TRANSPARENT, Color.argb(aMid, 255, 195, 45), edgeCol },
                new float[] { 0.48f, 0.78f, 1.0f }, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, W, H, pFill);
            pFill.setShader(null);
        }

        // 2. 44 Crisp High-Contrast Nintendo Comic Radial Speed-Lines shooting inward from screen border!
        if (b > 0.03f) {
            final int N = 44;
            final int[] lineCols = new int[] {
                Color.rgb(255, 255, 255),
                Color.rgb(255, 212, 32),
                Color.rgb(18, 196, 255),
                Color.rgb(255, 76, 138)
            };
            for (int i = 0; i < N; i++) {
                float baseAng = (float) (i * (Math.PI * 2.0 / N)) + (float) Math.sin(i * 1.73f) * 0.05f;
                float phase = (tSec * 13.0f + i * 0.618f) % 1.0f;
                float innerFrac = 0.34f + (1.0f - b) * 0.22f + phase * 0.25f;
                float outerFrac = 1.08f;
                float rIn = maxR * innerFrac;
                float rOut = maxR * outerFrac;
                float halfSpread = (0.012f + 0.016f * b) * (0.65f + 0.55f * ((i * 7) % 3) * 0.5f);

                float cosA = (float) Math.cos(baseAng);
                float sinA = (float) Math.sin(baseAng);
                float cosL = (float) Math.cos(baseAng - halfSpread);
                float sinL = (float) Math.sin(baseAng - halfSpread);
                float cosR = (float) Math.cos(baseAng + halfSpread);
                float sinR = (float) Math.sin(baseAng + halfSpread);

                tmpPath.reset();
                tmpPath.moveTo(vpx + cosA * rIn, vpy + sinA * rIn);
                tmpPath.lineTo(vpx + cosL * rOut, vpy + sinL * rOut);
                tmpPath.lineTo(vpx + cosR * rOut, vpy + sinR * rOut);
                tmpPath.close();

                int col = lineCols[(i + (int) (tSec * 20f)) & 3];
                int alpha = (int) (Math.min(1f, b * 1.30f) * (145 + 105 * (1f - phase)));
                pFill.setColor(Color.argb(Math.max(0, Math.min(255, alpha)),
                    Color.red(col), Color.green(col), Color.blue(col)));
                c.drawPath(tmpPath, pFill);
            }

            // Bold tilted Nintendo comic impact stamp popping on the right side during Super Boost!
            float sx = W - 188 * s;
            float sy = H - 318 * s;
            float spop = 1.0f + b * 0.16f + (float) Math.sin(tSec * 36.0) * 0.04f;
            c.save();
            c.rotate(-7.5f, sx, sy);
            c.scale(spop, spop, sx, sy);
            drawOutlinedText(c, "⚡ 超级加速!!", sx, sy, 34 * s,
                tfCandyTitle, Paint.Align.CENTER, Color.rgb(255, 244, 110), CANDY_INK, 8.0f * s, 3.0f * s);
            c.restore();
        }

        // 3. Crisp Golden-White Ignition Impact Flash on first 0.22s of Super Turbo!
        if (boostFlash > 0.01f) {
            float fu = Math.min(1f, boostFlash / 0.22f);
            pFill.setColor(Color.argb((int) (fu * 95), 255, 246, 185));
            c.drawRect(0, 0, W, H, pFill);
        }
    }

    private void drawCandyCombatHud(Canvas c, float W, float H, float s, float tSec) {
        float bp = Math.max(0f, Math.min(1f, beatPhase));
        float kickPulse = (float) Math.exp(-bp * 6.5f);

        // 0. FULL-SCREEN ANIME / MARIO-KART SUPER TURBO RADIAL SPEED-LINES (behind HUD widgets!)
        drawCandyBoostSpeedLines(c, W, H, s, tSec);

        // 1. TOP-LEFT CHUNKY STAGE CARD + OVERLAPPING SUNNY STAGE MEDAL
        float cardL = 74 * s, cardT = 26 * s, cardW = 472 * s, cardH = 128 * s;
        drawCandyPill(c, cardL, cardT, cardL + cardW, cardT + cardH, 32 * s,
            CREAM_TOP, CREAM_BOT, 4.6f * s, 6.5f * s);

        // Overlapping Sunny-Yellow Circular Stage Medal (100% Chinese!)
        float medalCx = 78 * s, medalCy = cardT + cardH * 0.5f, medalR = 54 * s;
        drawCandyCircle(c, medalCx, medalCy, medalR, MANGO_TOP, MANGO_BOT, 4.8f * s, 5.5f * s);
        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(19 * s);
        pText.setColor(CANDY_INK);
        c.drawText("关卡", medalCx, medalCy - 12 * s, pText);
        drawOutlinedText(c, String.format("%02d", wave), medalCx, medalCy + 28 * s, 44 * s,
            tfCandyTitle, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 7.0f * s, 2.5f * s);

        // Inside Stage Card: Stage Progress + Percentage
        float ix = cardL + 72 * s;
        float barW = cardW - 96 * s;
        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(23 * s);
        pText.setColor(CANDY_INK);
        c.drawText(String.format("第 %02d / 18 关", wave), ix, cardT + 34 * s, pText);

        drawOutlinedText(c, hp + "%", cardL + cardW - 24 * s, cardT + 36 * s, 28 * s,
            tfCandyBold, Paint.Align.RIGHT, CORAL_BOT, Color.WHITE, 4.5f * s, 0f);

        // Chunky Rounded Candy Progress Bar
        float barT = cardT + 46 * s, barB = cardT + 74 * s;
        tmpRect.set(ix, barT, ix + barW, barB);
        pFill.setShader(null);
        pFill.setColor(Color.rgb(218, 224, 240));
        c.drawRoundRect(tmpRect, 14 * s, 14 * s, pFill);

        float hpFrac = Math.max(0.05f, Math.min(1f, (float) hp / (float) maxHp));
        float fillR = ix + Math.max(26 * s, barW * hpFrac);
        tmpRect.set(ix, barT, Math.min(ix + barW, fillR), barB);
        pFill.setShader(new LinearGradient(ix, barT, ix + barW, barT, SKY_TOP, MINT_TOP, Shader.TileMode.CLAMP));
        c.drawRoundRect(tmpRect, 14 * s, 14 * s, pFill);
        pFill.setShader(null);
        tmpShine.set(ix + 6 * s, barT + 4 * s, Math.min(ix + barW - 6 * s, fillR - 6 * s), barT + 12 * s);
        pFill.setColor(Color.argb(140, 255, 255, 255));
        c.drawRoundRect(tmpShine, 4 * s, 4 * s, pFill);
        tmpRect.set(ix, barT, ix + barW, barB);
        pStroke.setColor(CANDY_INK);
        pStroke.setStrokeWidth(3.4f * s);
        c.drawRoundRect(tmpRect, 14 * s, 14 * s, pStroke);

        // 3 Chunky Vector 5-Point Golden Stars!
        float starY = cardT + 102 * s;
        for (int i = 0; i < 3; i++) {
            drawStarIcon(c, ix + 18 * s + i * 44 * s, starY, 16.5f * s, i < energy, s);
        }
        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(19 * s);
        pText.setColor(Color.rgb(92, 84, 134));
        c.drawText("金星 " + energy + "/3 · " + skinName, ix + 150 * s, starY + 7 * s, pText);

        // 2. HEARTS + POWERUP & DOUBLE-JUMP CANDY PILLS (UNDER TOP-LEFT CARD)
        float py = cardT + cardH + 14 * s;
        float px = 34 * s;
        float pillH = 46 * s;

        // Feature 1: 3 Glossy Red-Pink Cartoon Hearts Capsule in Kids Mode!
        if (kidsMode) {
            float hW = 160 * s;
            drawCandyPill(c, px, py, px + hW, py + pillH, 23 * s, CREAM_TOP, CREAM_BOT, 3.8f * s, 4.5f * s);
            for (int hi = 0; hi < maxHearts; hi++) {
                float hx = px + 34 * s + hi * 46 * s;
                float hy = py + pillH * 0.5f + 1 * s;
                float hPop = (hi < hearts) ? (1.0f + kickPulse * 0.07f) : 1.0f;
                drawHeartIcon(c, hx, hy, 15.5f * s * hPop, hi < hearts, s);
            }
            px += hW + 12 * s;
        }

        // Crystal Gem Counter Pill
        float gemW = 138 * s;
        drawCandyPill(c, px, py, px + gemW, py + pillH, 23 * s, SKY_TOP, SKY_BOT, 3.6f * s, 4.5f * s);
        drawGemIcon(c, px + 28 * s, py + pillH * 0.5f, 13.5f * s, s);
        drawOutlinedText(c, String.valueOf(crystals), px + 54 * s, py + 32 * s, 25 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.2f * s, 1.5f * s);
        px += gemW + 12 * s;

        // Scheme A Double-Jump Tactical Pill
        boolean djReady = (airJumps > 0);
        float djW = 166 * s;
        drawCandyPill(c, px, py, px + djW, py + pillH, 23 * s,
            djReady ? MANGO_TOP : Color.rgb(225, 225, 236),
            djReady ? MANGO_BOT : Color.rgb(186, 188, 206), 3.6f * s, 4.5f * s);
        drawCandyCircle(c, px + 26 * s, py + pillH * 0.5f, 11 * s,
            djReady ? MINT_TOP : Color.rgb(160, 164, 182),
            djReady ? MINT_BOT : Color.rgb(130, 134, 152), 2.5f * s, 0f);
        drawOutlinedText(c, djReady ? "二段跳 OK" : "充能中", px + 46 * s, py + 31 * s, 21 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 4.8f * s, 1.5f * s);
        px += djW + 12 * s;

        if (hasShield) {
            float shW = 156 * s;
            drawCandyPill(c, px, py, px + shW, py + pillH, 23 * s, MINT_TOP, MINT_BOT, 3.6f * s, 4.5f * s);
            drawShieldIcon(c, px + 28 * s, py + pillH * 0.5f, 13 * s, s);
            drawOutlinedText(c, "糖果护盾", px + 48 * s, py + 31 * s, 21 * s,
                tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 4.8f * s, 1.5f * s);
            px += shW + 12 * s;
        }
        if (magnetSec > 0.05f) {
            float mgW = 162 * s;
            drawCandyPill(c, px, py, px + mgW, py + pillH, 23 * s, BERRY_TOP, BERRY_BOT, 3.6f * s, 4.5f * s);
            drawMagnetIcon(c, px + 28 * s, py + pillH * 0.5f, 12.5f * s, s);
            drawOutlinedText(c, String.format("吸星 %.1f秒", magnetSec), px + 50 * s, py + 31 * s, 21 * s,
                tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 4.8f * s, 1.5f * s);
        }

        // Optional Performance Pill
        if (showPerf) {
            drawCandyPill(c, 34 * s, py + pillH + 12 * s, 540 * s, py + pillH + 54 * s, 21 * s,
                Color.argb(225, 30, 27, 75), Color.argb(235, 48, 42, 108), 3.0f * s, 3.5f * s);
            pText.setTypeface(tfCandyBold);
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(19 * s);
            pText.setColor(Color.rgb(165, 243, 252));
            c.drawText(String.format("%.0f FPS | GPU %.2f ms | %s | %s", fps, gpuMs, tfLabel, luauMode),
                54 * s, py + pillH + 40 * s, pText);
        }

        // 3. TOP-RIGHT ROUND PAUSE PILL + BOUNCY TILTED 100% CHINESE COMBO STICKER
        float pauseR = 34 * s;
        float pauseCx = W - 64 * s, pauseCy = 64 * s;
        rectPauseBtn.set(pauseCx - pauseR, pauseCy - pauseR, pauseCx + pauseR, pauseCy + pauseR);
        drawCandyCircle(c, pauseCx, pauseCy, pauseR, CORAL_TOP, CORAL_BOT, 4.4f * s, 5.5f * s);
        pFill.setShader(null);
        pFill.setColor(Color.WHITE);
        tmpRect.set(pauseCx - 13 * s, pauseCy - 14 * s, pauseCx - 4 * s, pauseCy + 14 * s);
        c.drawRoundRect(tmpRect, 4 * s, 4 * s, pFill);
        tmpRect.set(pauseCx + 4 * s, pauseCy - 14 * s, pauseCx + 13 * s, pauseCy + 14 * s);
        c.drawRoundRect(tmpRect, 4 * s, 4 * s, pFill);

        // Tilted Bouncy Combo Sticker Badge (100% Chinese!)
        float cw = 256 * s, ch = 108 * s;
        float ccx = W - 262 * s, ccy = 82 * s;
        float comboPop = 1.0f + kickPulse * 0.055f + (beatFlash > 0.05f ? 0.04f : 0f);
        c.save();
        c.rotate(-4.0f, ccx, ccy);
        c.scale(comboPop, comboPop, ccx, ccy);
        drawCandyPill(c, ccx - cw * 0.5f, ccy - ch * 0.5f, ccx + cw * 0.5f, ccy + ch * 0.5f, 34 * s,
            MANGO_TOP, Color.rgb(255, 134, 62), 4.8f * s, 6.5f * s);
        drawOutlinedText(c, "x" + Math.max(1, combo), ccx - cw * 0.5f + 24 * s, ccy + 24 * s, 66 * s,
            tfCandyTitle, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 9.0f * s, 3.0f * s);
        drawOutlinedText(c, combo >= 4 ? "超厉害!" : "连击!", ccx + cw * 0.5f - 22 * s, ccy - 4 * s, 28 * s,
            tfCandyTitle, Paint.Align.RIGHT, Color.rgb(255, 250, 190), CANDY_INK, 5.5f * s, 2.0f * s);
        drawOutlinedText(c, kidsMode ? "宝宝模式" : "挑战模式", ccx + cw * 0.5f - 22 * s, ccy + 28 * s, 20 * s,
            tfCandyBold, Paint.Align.RIGHT, Color.WHITE, CANDY_INK, 4.5f * s, 1.5f * s);
        c.restore();

        // 4. DYNAMIC CENTER PRAISE SPEECH-RIBBON BANNER
        if (banner != null && banner.length() > 0) {
            pText.setTypeface(tfCandyBold);
            pText.setTextSize(26 * s);
            float bw = Math.min(W * 0.72f, Math.max(430 * s, pText.measureText(banner) + 128 * s));
            float bx0 = (W - bw) * 0.5f;
            float by0 = 172 * s;
            float bh = 58 * s;
            drawCandyPill(c, bx0, by0, bx0 + bw, by0 + bh, 29 * s, MANGO_TOP, MANGO_BOT, 4.2f * s, 5.5f * s);
            drawSparkle4(c, bx0 + 30 * s, by0 + bh * 0.5f, 13 * s, Color.WHITE, s);
            drawSparkle4(c, bx0 + bw - 30 * s, by0 + bh * 0.5f, 13 * s, Color.WHITE, s);
            drawOutlinedText(c, banner, W * 0.5f, by0 + 39 * s, 26 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 5.8f * s, 2.0f * s);
        }

        // 5. BOTTOM-CENTER NINTENDO MUSICAL BEAT CAPSULE (BOUNCING CANDY ORBS + GOLDEN STAR)
        boolean hasBoss = (bossName != null && bossName.length() > 0 && bossMaxHp > 0f);
        float beatY = hasBoss ? (H - 182 * s) : (H - 108 * s);
        float halfW = 228 * s;
        float cx = W * 0.5f;
        boolean hitWindow = (bp <= 0.18f || bp >= 0.82f);

        drawCandyPill(c, cx - halfW - 22 * s, beatY - 21 * s, cx + halfW + 22 * s, beatY + 21 * s, 21 * s,
            Color.argb(235, 255, 253, 245), Color.argb(235, 240, 232, 218), 3.8f * s, 4.5f * s);
        tmpRect.set(cx - halfW, beatY - 6 * s, cx + halfW, beatY + 6 * s);
        pFill.setShader(null);
        pFill.setColor(Color.rgb(220, 214, 238));
        c.drawRoundRect(tmpRect, 6 * s, 6 * s, pFill);

        float dist2 = ((1.5f - bp) % 1f) * (halfW - 14 * s);
        drawCandyCircle(c, cx - dist2, beatY, 8.5f * s, BERRY_TOP, BERRY_BOT, 2.2f * s, 0f);
        drawCandyCircle(c, cx + dist2, beatY, 8.5f * s, BERRY_TOP, BERRY_BOT, 2.2f * s, 0f);

        float dist = (1f - bp) * (halfW - 14 * s);
        int orbTop = (beatFlash > 0.05f || hitWindow) ? MANGO_TOP : SKY_TOP;
        int orbBot = (beatFlash > 0.05f || hitWindow) ? CORAL_TOP : SKY_BOT;
        drawCandyCircle(c, cx - dist, beatY, 13.5f * s, orbTop, orbBot, 3.0f * s, 1.8f * s);
        drawCandyCircle(c, cx + dist, beatY, 13.5f * s, orbTop, orbBot, 3.0f * s, 1.8f * s);

        float starR = (21f + kickPulse * 8.5f + (beatFlash > 0.05f ? 5f : 0f)) * s;
        if (beatFlash > 0.05f || hitWindow) {
            pFill.setColor(Color.argb(120, 255, 232, 92));
            c.drawCircle(cx, beatY, starR * 1.45f, pFill);
        }
        drawStarIcon(c, cx, beatY, starR, true, s);

        // 6. BOTTOM BOSS HP GAUGE (糖果大王) OR CLEAN SWITCH CONTROL STRIP
        if (hasBoss) {
            float bw = 880 * s, bh = 114 * s;
            float bx0 = (W - bw) * 0.5f, by0 = H - bh - 24 * s;
            drawCandyPill(c, bx0, by0, bx0 + bw, by0 + bh, 34 * s,
                CREAM_TOP, CREAM_BOT, 5.0f * s, 7.0f * s);

            drawCrownIcon(c, bx0 + 46 * s, by0 + 31 * s, 18 * s, s);
            drawOutlinedText(c, bossName, bx0 + 78 * s, by0 + 39 * s, 27 * s,
                tfCandyBold, Paint.Align.LEFT, BERRY_BOT, Color.WHITE, 4.0f * s, 0f);
            drawOutlinedText(c, String.format("体力 %.0f / %.0f", bossHp, bossMaxHp),
                bx0 + bw - 34 * s, by0 + 39 * s, 25 * s,
                tfCandyBold, Paint.Align.RIGHT, CORAL_BOT, Color.WHITE, 4.0f * s, 0f);

            float ibx = bx0 + 34 * s, ibw = bw - 68 * s;
            float hbT = by0 + 50 * s, hbB = by0 + 80 * s;
            tmpRect.set(ibx, hbT, ibx + ibw, hbB);
            pFill.setShader(null);
            pFill.setColor(Color.rgb(225, 218, 235));
            c.drawRoundRect(tmpRect, 15 * s, 15 * s, pFill);

            float bFrac = Math.max(0f, Math.min(1f, bossHp / bossMaxHp));
            if (bFrac > 0.01f) {
                float fr = ibx + Math.max(28 * s, ibw * bFrac);
                tmpRect.set(ibx, hbT, Math.min(ibx + ibw, fr), hbB);
                pFill.setShader(new LinearGradient(ibx, hbT, ibx + ibw, hbT, CORAL_TOP, BERRY_TOP, Shader.TileMode.CLAMP));
                c.drawRoundRect(tmpRect, 15 * s, 15 * s, pFill);
                pFill.setShader(null);
                tmpShine.set(ibx + 7 * s, hbT + 4 * s, Math.min(ibx + ibw - 7 * s, fr - 7 * s), hbT + 13 * s);
                pFill.setColor(Color.argb(145, 255, 255, 255));
                c.drawRoundRect(tmpShine, 5 * s, 5 * s, pFill);
            }
            tmpRect.set(ibx, hbT, ibx + ibw, hbB);
            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(3.6f * s);
            c.drawRoundRect(tmpRect, 15 * s, 15 * s, pStroke);

            float pw2 = ibw * 0.68f, px2 = (W - pw2) * 0.5f;
            tmpRect.set(px2, by0 + 88 * s, px2 + pw2, by0 + 101 * s);
            pFill.setColor(Color.rgb(230, 224, 212));
            c.drawRoundRect(tmpRect, 7 * s, 7 * s, pFill);
            tmpRect.set(px2, by0 + 88 * s, px2 + pw2 * bFrac, by0 + 101 * s);
            pFill.setColor(MANGO_BOT);
            c.drawRoundRect(tmpRect, 7 * s, 7 * s, pFill);
            tmpRect.set(px2, by0 + 88 * s, px2 + pw2, by0 + 101 * s);
            pStroke.setColor(CANDY_INK);
            pStroke.setStrokeWidth(2.4f * s);
            c.drawRoundRect(tmpRect, 7 * s, 7 * s, pStroke);
        } else {
            drawCandyControlStrip(c, W, H - 36 * s, false, s);
        }

        // 7. BOTTOM-RIGHT MARIO-KART TURBO BOOST BUTTON + LIVE ANIMATED KM/H SPEEDOMETER!
        boolean boosting = (dashPct > 0.03f);
        boolean ready = (dashReady >= 0.99f);
        float boostR = 74 * s;
        float boostCx = W - 112 * s;
        float boostCy = H - 120 * s;
        rectBoostBtn.set(boostCx - boostR - 14 * s, boostCy - boostR - 14 * s,
                         boostCx + boostR + 14 * s, boostCy + boostR + 14 * s);

        // Live KM/H Speedometer Pill right above the Turbo button!
        float spdW = 198 * s, spdH = 54 * s;
        float spdL = W - 216 * s, spdT = boostCy - boostR - 72 * s;
        float spdScale = boosting ? (1.08f + (float) Math.sin(tSec * 28.0) * 0.04f) : 1.0f;
        c.save();
        c.rotate(boosting ? -3.5f : 0f, spdL + spdW * 0.5f, spdT + spdH * 0.5f);
        c.scale(spdScale, spdScale, spdL + spdW * 0.5f, spdT + spdH * 0.5f);
        drawCandyPill(c, spdL, spdT, spdL + spdW, spdT + spdH, 27 * s,
            boosting ? CORAL_TOP : CREAM_TOP,
            boosting ? MANGO_BOT : CREAM_BOT, 4.0f * s, 5.0f * s);
        drawOutlinedText(c, String.valueOf(speedKmh), spdL + 112 * s, spdT + 38 * s, boosting ? 36 * s : 31 * s,
            tfCandyTitle, Paint.Align.RIGHT, boosting ? Color.rgb(255, 252, 190) : Color.rgb(24, 152, 244),
            CANDY_INK, 6.2f * s, 2.0f * s);
        drawOutlinedText(c, "KM/H", spdL + 120 * s, spdT + 36 * s, 18 * s,
            tfCandyBold, Paint.Align.LEFT, boosting ? Color.WHITE : CANDY_INK,
            boosting ? CANDY_INK : Color.WHITE, 4.0f * s, 0f);
        c.restore();

        // Outer glowing halo when Ready or Boosting!
        float btnPop = boosting ? (1.10f + (float) Math.sin(tSec * 32.0) * 0.055f)
                     : (ready ? (1.0f + kickPulse * 0.06f) : 0.94f);
        c.save();
        c.scale(btnPop, btnPop, boostCx, boostCy);
        if (boosting || ready) {
            pFill.setShader(null);
            pFill.setColor(boosting ? Color.argb(145, 255, 230, 82) : Color.argb(85, 78, 224, 255));
            c.drawCircle(boostCx, boostCy, boostR + 13 * s, pFill);
        }
        drawCandyCircle(c, boostCx, boostCy, boostR,
            boosting ? CORAL_TOP : (ready ? MANGO_TOP : Color.rgb(198, 204, 224)),
            boosting ? Color.rgb(255, 118, 28) : (ready ? MANGO_BOT : Color.rgb(154, 162, 186)),
            5.0f * s, 6.5f * s);

        // Circular Nitro Charge Arc around the Boost Button!
        float sweep = Math.max(0f, Math.min(1f, boosting ? dashPct : dashReady)) * 360f;
        tmpRect.set(boostCx - boostR + 8 * s, boostCy - boostR + 8 * s,
                    boostCx + boostR - 8 * s, boostCy + boostR - 8 * s);
        pStroke.setColor(boosting ? Color.rgb(255, 252, 160) : (ready ? Color.WHITE : SKY_TOP));
        pStroke.setStrokeWidth(7.5f * s);
        c.drawArc(tmpRect, -90f, sweep, false, pStroke);

        // Bold Chinese Turbo Label inside button!
        drawOutlinedText(c, boosting ? "极速!" : (ready ? "冲刺!" : "充能"),
            boostCx, boostCy + 8 * s, boosting ? 36 * s : 32 * s,
            tfCandyTitle, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 6.8f * s, 2.2f * s);
        drawOutlinedText(c, boosting ? "氮气全开" : "[Y / R2]",
            boostCx, boostCy + 36 * s, 17 * s,
            tfCandyBold, Paint.Align.CENTER, Color.rgb(255, 250, 195), CANDY_INK, 4.2f * s, 1.0f * s);
        if (boosting || ready) {
            drawSparkle4(c, boostCx - boostR * 0.62f, boostCy - boostR * 0.56f, 11 * s, Color.WHITE, s);
            drawSparkle4(c, boostCx + boostR * 0.64f, boostCy - boostR * 0.42f, 9 * s, Color.rgb(255, 248, 160), s);
        }
        c.restore();
    }

    private void drawCandyPauseOverlay(Canvas c, float W, float H, float s) {
        pFill.setShader(null);
        pFill.setColor(Color.argb(150, 26, 36, 86));
        c.drawRect(0, 0, W, H, pFill);

        // Left: Chunky Cream Pause Card (100% Chinese + Kids Mode & Dress-Up!)
        float mx = W * 0.11f, my = H * 0.14f, mw = 680 * s, mh = 760 * s;
        drawCandyPill(c, mx, my, mx + mw, my + mh, 40 * s, CREAM_TOP, CREAM_BOT, 5.5f * s, 9.0f * s);
        drawOutlinedText(c, "休息一下 · 暂停菜单", mx + 44 * s, my + 78 * s, 42 * s,
            tfCandyTitle, Paint.Align.LEFT, MANGO_BOT, CANDY_INK, 7.5f * s, 3.0f * s);

        String[] labels = new String[] {
            "继续赛跑！",
            "重新开始这一关",
            "游玩模式：" + (kidsMode ? "宝宝糖果模式（3颗心）" : "挑战竞速模式（全速）"),
            "更换赛车造型：" + skinName,
            "音乐和音效：" + (muted ? "静音" : "已开启"),
            "切换其他游戏卡带 [R1]"
        };
        for (int i = 0; i < 6; i++) {
            float iy = my + 118 * s + i * 98 * s;
            rectPauseItems[i].set(mx + 38 * s, iy, mx + mw - 38 * s, iy + 80 * s);
            boolean sel = (i == pauseCursor);
            drawCandyPill(c, rectPauseItems[i].left, rectPauseItems[i].top,
                rectPauseItems[i].right, rectPauseItems[i].bottom, 26 * s,
                sel ? MINT_TOP : Color.rgb(255, 255, 255),
                sel ? MINT_BOT : Color.rgb(235, 232, 245),
                sel ? 4.4f * s : 3.0f * s, sel ? 5.5f * s : 3.0f * s);
            if (sel) {
                drawOutlinedText(c, "▶  " + labels[i], rectPauseItems[i].left + 32 * s, rectPauseItems[i].centerY() + 11 * s,
                    28 * s, tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.8f * s, 2.0f * s);
            } else {
                pText.setTypeface(tfCandyBold);
                pText.setTextAlign(Paint.Align.LEFT);
                pText.setTextSize(27 * s);
                pText.setColor(CANDY_INK);
                c.drawText("    " + labels[i], rectPauseItems[i].left + 32 * s, rectPauseItems[i].centerY() + 11 * s, pText);
            }
        }

        // Right: Candy Garage & Live Info Card
        float lx = mx + mw + 44 * s, ly = my, lw = 680 * s, lh = 760 * s;
        drawCandyPill(c, lx, ly, lx + lw, ly + lh, 40 * s, CREAM_TOP, CREAM_BOT, 5.5f * s, 9.0f * s);
        drawOutlinedText(c, "糖果车库 · 赛车小贴士", lx + 44 * s, ly + 78 * s, 40 * s,
            tfCandyTitle, Paint.Align.LEFT, BERRY_BOT, CANDY_INK, 7.0f * s, 3.0f * s);

        drawCandyPill(c, lx + 42 * s, ly + 116 * s, lx + lw - 42 * s, ly + 178 * s, 24 * s,
            CORAL_TOP, CORAL_BOT, 3.8f * s, 4.5f * s);
        drawOutlinedText(c, "当前座驾：" + skinName, lx + 74 * s, ly + 157 * s, 27 * s,
            tfCandyBold, Paint.Align.LEFT, Color.WHITE, CANDY_INK, 5.2f * s, 1.5f * s);

        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(26 * s);
        pText.setColor(CANDY_INK);
        c.drawText("★  按 A 键或点屏幕都能跳高高！", lx + 46 * s, ly + 250 * s, pText);
        c.drawText("★  空中再按一次 A 可以炫酷二段跳！", lx + 46 * s, ly + 312 * s, pText);
        c.drawText("★  按 L1 可以切到马里奥赛车追尾视角！", lx + 46 * s, ly + 374 * s, pText);
        c.drawText("★  连续吃水晶会弹出八音盒音乐喔！", lx + 46 * s, ly + 436 * s, pText);
        c.drawText("★  方向键 ◀ / ▶ 可以随便挑 18 条赛道！", lx + 46 * s, ly + 498 * s, pText);

        pText.setTextSize(21 * s);
        pText.setColor(Color.rgb(92, 86, 134));
        c.drawText(String.format("引擎状态: %s · %.0f FPS · GPU %.2f ms · 热重载 :19877", gpuName, fps, gpuMs),
            lx + 46 * s, ly + 635 * s, pText);
    }

    private void drawCandyEndOverlay(Canvas c, float W, float H, float s, boolean victory, float tSec) {
        pFill.setShader(null);
        pFill.setColor(Color.argb(145, 26, 36, 86));
        c.drawRect(0, 0, W, H, pFill);

        float cw = 1020 * s, ch = 660 * s;
        float cx = (W - cw) * 0.5f, cy = (H - ch) * 0.5f;
        drawCandyPill(c, cx, cy, cx + cw, cy + ch, 44 * s, CREAM_TOP, CREAM_BOT, 6.0f * s, 10.0f * s);

        drawOutlinedGradientText(c, victory ? "太棒啦！通关啦！" : "加油！再来一次！", W * 0.5f, cy + 120 * s, 82 * s,
            tfCandyTitle, Paint.Align.CENTER,
            victory ? MANGO_TOP : CORAL_TOP, victory ? Color.rgb(255, 132, 54) : CORAL_BOT,
            CANDY_INK, 14 * s, 7 * s);

        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(28 * s);
        pText.setColor(BERRY_BOT);
        c.drawText(stageName + "  ·  座驾：" + skinName, W * 0.5f, cy + 174 * s, pText);

        // Big 3-Star Showcase
        for (int i = 0; i < 3; i++) {
            float sx = W * 0.5f + (i - 1) * 124 * s;
            float sy = cy + 278 * s + (i == 1 ? -14 * s : 6 * s);
            drawStarIcon(c, sx, sy, i == 1 ? 48 * s : 40 * s, i < energy, s);
        }

        pText.setTypeface(tfCandyBold);
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(31 * s);
        pText.setColor(CANDY_INK);
        c.drawText(String.format("用时 %s   ·   最高连击 %d次   ·   糖果水晶 %d颗",
            formatTime(clearTime), Math.max(1, maxCombo), crystals), W * 0.5f, cy + 412 * s, pText);

        float by = cy + ch - 110 * s;
        if (victory) {
            int nextLv = (wave % 18) + 1;
            float nextW = 430 * s, repW = 280 * s, gap = 36 * s;
            float left0 = W * 0.5f - (nextW + repW + gap) * 0.5f;
            rectNextLevelBtn.set(left0, by - 48 * s, left0 + nextW, by + 48 * s);
            rectReplayBtn.set(left0 + nextW + gap, by - 48 * s, left0 + nextW + gap + repW, by + 48 * s);

            float sc = 1.0f + 0.025f * (float) Math.sin(tSec * 5.0);
            c.save();
            c.scale(sc, sc, rectNextLevelBtn.centerX(), by);
            drawCandyPill(c, rectNextLevelBtn.left, rectNextLevelBtn.top, rectNextLevelBtn.right, rectNextLevelBtn.bottom,
                48 * s, MINT_TOP, MINT_BOT, 5.0f * s, 7.0f * s);
            drawCandyCircle(c, rectNextLevelBtn.left + 48 * s, by, 26 * s, MANGO_TOP, MANGO_BOT, 3.8f * s, 2.5f * s);
            drawOutlinedText(c, "A", rectNextLevelBtn.left + 48 * s, by + 10 * s, 30 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 5.5f * s, 1.5f * s);
            drawOutlinedText(c, String.format("进入第 %02d 关！", nextLv), rectNextLevelBtn.centerX() + 26 * s, by + 13 * s, 36 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 7.0f * s, 2.5f * s);
            c.restore();

            drawCandyPill(c, rectReplayBtn.left, rectReplayBtn.top, rectReplayBtn.right, rectReplayBtn.bottom,
                48 * s, SKY_TOP, SKY_BOT, 4.6f * s, 6.5f * s);
            drawCandyCircle(c, rectReplayBtn.left + 44 * s, by, 24 * s, CORAL_TOP, CORAL_BOT, 3.4f * s, 2.0f * s);
            drawOutlinedText(c, "B", rectReplayBtn.left + 44 * s, by + 9 * s, 27 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 5.0f * s, 1.5f * s);
            drawOutlinedText(c, "重玩本关", rectReplayBtn.centerX() + 22 * s, by + 12 * s, 32 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 6.2f * s, 2.0f * s);
        } else {
            float bx = W * 0.5f;
            rectReplayBtn.set(bx - 260 * s, by - 48 * s, bx + 260 * s, by + 48 * s);
            rectNextLevelBtn.setEmpty();
            float sc = 1.0f + 0.025f * (float) Math.sin(tSec * 5.0);
            c.save();
            c.scale(sc, sc, bx, by);
            drawCandyPill(c, rectReplayBtn.left, rectReplayBtn.top, rectReplayBtn.right, rectReplayBtn.bottom,
                48 * s, MINT_TOP, MINT_BOT, 5.0f * s, 7.0f * s);
            drawOutlinedText(c, "按 A 再玩一局！", bx, by + 13 * s, 38 * s,
                tfCandyBold, Paint.Align.CENTER, Color.WHITE, CANDY_INK, 7.0f * s, 2.5f * s);
            c.restore();
        }
    }

    // =========================================================================
    // LEGACY CYBERPUNK UI (FOR NEON RAIN HARBOR / LANTERN MIST / EMBER CRYPT)
    // =========================================================================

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

        // Neon metallic Title Typography
        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        pText.setTextAlign(Paint.Align.CENTER);
        pText.setTextSize(116 * s);
        String heroTitle = "NEON RAIN HARBOR";
        pText.setColor(Color.argb(150, 236, 72, 153));
        c.drawText(heroTitle, W * 0.5f + 5 * s, H * 0.34f + 5 * s, pText);
        pText.setShader(new LinearGradient(W * 0.25f, H * 0.22f, W * 0.75f, H * 0.38f,
            Color.rgb(0, 245, 255), Color.rgb(244, 114, 182), Shader.TileMode.CLAMP));
        c.drawText(heroTitle, W * 0.5f, H * 0.34f, pText);
        pText.setShader(null);

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextSize(28 * s);
        pText.setColor(Color.rgb(190, 225, 255));
        c.drawText("赛博霓虹雨夜  //  3D PBR · JOLT PHYSICS v5.2 · glTF .GLB SKELETAL ENGINE", W * 0.5f, H * 0.42f, pText);

        // Pulsing Engage Button
        rectStartBtn.set(W * 0.5f - 260 * s, H * 0.56f, W * 0.5f + 260 * s, H * 0.56f + 96 * s);
        int glowA = (int) (175 + 75 * pulse);
        drawAngledBox(c, rectStartBtn.left, rectStartBtn.top, rectStartBtn.width(), rectStartBtn.height(), 20 * s,
            Color.argb(215, 10, 32, 54), Color.argb(glowA, 56, 248, 255), 4f * s);
        pText.setTextSize(38 * s);
        pText.setColor(Color.WHITE);
        c.drawText("PRESS [A] / 点此开战", rectStartBtn.centerX(), rectStartBtn.centerY() + 13 * s, pText);

        // Bottom Engine & Controls footer
        pText.setTextSize(23 * s);
        pText.setColor(Color.rgb(165, 200, 230));
        c.drawText("[A] 跳跃/二段跳   [X] 三段斩/空中下劈   [B] 冲刺   [L1] 完美弹反   [Y] 过载   [Start] 暂停", W * 0.5f, H * 0.86f, pText);
        pText.setTextSize(21 * s);
        pText.setColor(Color.rgb(110, 155, 195));
        c.drawText(String.format("%s · %s · Jolt v5.2 120Hz CCD · Luau %s · :19877", gpuName, tfLabel, luauMode), W * 0.5f, H * 0.92f, pText);
    }

    private void drawCombatHud(Canvas c, float W, float H, float s, float pulse) {
        // 1. Top-Left Panel
        float px = 28 * s, py = 24 * s, pw = 540 * s, ph = 132 * s;
        drawAngledBox(c, px, py, pw, ph, 18 * s, Color.argb(195, 7, 14, 28), Color.argb(225, 34, 211, 238), 2.8f * s);

        float bx = px + 146 * s;
        if (portraitBmp != null) {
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
        c.drawText("KAI-09", bx, py + 38 * s, pText);
        pText.setTextAlign(Paint.Align.RIGHT);
        pText.setColor(Color.rgb(52, 211, 153));
        c.drawText(hp + " / " + maxHp, px + pw - 32 * s, py + 38 * s, pText);

        // HP bar
        float barW = pw - 178 * s;
        pFill.setColor(Color.argb(220, 22, 34, 54));
        c.drawRect(bx, py + 48 * s, bx + barW, py + 74 * s, pFill);
        float hpFrac = Math.max(0f, Math.min(1f, (float) hp / (float) maxHp));
        pFill.setShader(new LinearGradient(bx, 0, bx + barW, 0,
            Color.rgb(16, 185, 129), Color.rgb(56, 248, 255), Shader.TileMode.CLAMP));
        c.drawRect(bx, py + 48 * s, bx + barW * hpFrac, py + 74 * s, pFill);
        pFill.setShader(null);

        // 3 Overdrive Energy Cells
        float cellGap = 10 * s;
        float cellW = (barW - cellGap * (maxEnergy - 1)) / maxEnergy;
        for (int i = 0; i < maxEnergy; i++) {
            float cx = bx + i * (cellW + cellGap);
            boolean filled = i < energy;
            if (filled && energy >= maxEnergy) {
                pFill.setColor(Color.rgb(56, 248, 255));
            } else if (filled) {
                pFill.setColor(Color.rgb(14, 185, 233));
            } else {
                pFill.setColor(Color.argb(200, 26, 38, 60));
            }
            c.drawRect(cx, py + 86 * s, cx + cellW, py + 110 * s, pFill);
        }
        if (energy >= maxEnergy) {
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(19 * s);
            pText.setColor(Color.argb((int) (180 + 75 * pulse), 253, 224, 71));
            c.drawText("[Y] OVERDRIVE READY!", bx, py + 106 * s, pText);
        }

        // 2. Top-Right Combo + Pause Button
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
            Color.argb(225, 236, 72, 153), 2.8f * s);

        String rank = combo >= 20 ? "S" : (combo >= 12 ? "A" : (combo >= 5 ? "B" : "C"));
        pText.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        pText.setTextAlign(Paint.Align.LEFT);
        pText.setTextSize(82 * s);
        pText.setColor(combo >= 20 ? Color.rgb(56, 248, 255) : Color.rgb(244, 114, 182));
        c.drawText(rank, rx + 26 * s, ry + 88 * s, pText);

        pText.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
        pText.setTextSize(30 * s);
        pText.setColor(Color.WHITE);
        c.drawText(combo + " HIT", rx + 128 * s, ry + 56 * s, pText);
        pText.setTextSize(22 * s);
        pText.setColor(Color.rgb(244, 114, 182));
        c.drawText("WAVE " + wave + " / " + totalWaves, rx + 128 * s, ry + 96 * s, pText);

        if (showPerf) {
            drawAngledBox(c, 28 * s, 168 * s, 510 * s, 44 * s, 10 * s, Color.argb(175, 6, 12, 22), Color.rgb(56, 189, 248), 1.6f * s);
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(20 * s);
            pText.setColor(Color.rgb(186, 230, 253));
            c.drawText(String.format("%.0f FPS | GPU %.2f ms | %s | %s", fps, gpuMs, tfLabel, luauMode), 46 * s, 198 * s, pText);
        }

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

        if (bossName != null && bossName.length() > 0 && bossMaxHp > 0f) {
            float bw = 920 * s, bh = 104 * s;
            float bx0 = (W - bw) * 0.5f, by0 = H - bh - 28 * s;
            int borderCol = bossPhase >= 2 ? Color.rgb(251, 146, 60) : Color.rgb(244, 63, 94);
            drawAngledBox(c, bx0, by0, bw, bh, 20 * s, Color.argb(215, 16, 8, 22), borderCol, 3.2f * s);

            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(26 * s);
            pText.setColor(Color.rgb(254, 205, 211));
            c.drawText(bossName + (bossPhase >= 2 ? "  //  PHASE 2 OVERHEAT" : "  //  PHASE 1"), bx0 + 36 * s, by0 + 34 * s, pText);

            pText.setTextAlign(Paint.Align.RIGHT);
            pText.setColor(Color.rgb(251, 191, 36));
            c.drawText(String.format("POSTURE %.0f%%", (bossPosture / bossMaxPosture) * 100f), bx0 + bw - 36 * s, by0 + 34 * s, pText);

            float ibw = bw - 72 * s;
            pFill.setColor(Color.rgb(34, 20, 38));
            c.drawRect(bx0 + 36 * s, by0 + 46 * s, bx0 + 36 * s + ibw, by0 + 70 * s, pFill);
            float bFrac = Math.max(0f, Math.min(1f, bossHp / bossMaxHp));
            pFill.setShader(new LinearGradient(bx0, 0, bx0 + bw, 0, Color.rgb(225, 29, 72), Color.rgb(244, 114, 182), Shader.TileMode.CLAMP));
            c.drawRect(bx0 + 36 * s, by0 + 46 * s, bx0 + 36 * s + ibw * bFrac, by0 + 70 * s, pFill);
            pFill.setShader(null);

            float pw2 = ibw * 0.72f;
            float px2 = (W - pw2) * 0.5f;
            pFill.setColor(Color.rgb(34, 26, 20));
            c.drawRect(px2, by0 + 78 * s, px2 + pw2, by0 + 92 * s, pFill);
            float pFrac = Math.max(0f, Math.min(1f, bossPosture / bossMaxPosture));
            pFill.setColor(Color.rgb(251, 191, 36));
            c.drawRect(px2, by0 + 78 * s, px2 + pw2 * pFrac, by0 + 92 * s, pFill);
        } else {
            pText.setTextAlign(Paint.Align.LEFT);
            pText.setTextSize(22 * s);
            pText.setColor(Color.argb(215, 195, 225, 245));
            c.drawText("[A] 跳跃/二段跳   [X] 三段斩/空中下劈   [B] 冲刺   [L1] 完美弹反   [Y] 过载", 34 * s, H - 30 * s, pText);
        }
    }

    private void drawPauseOverlay(Canvas c, float W, float H, float s) {
        pFill.setShader(null);
        pFill.setColor(Color.argb(190, 5, 10, 20));
        c.drawRect(0, 0, W, H, pFill);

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
