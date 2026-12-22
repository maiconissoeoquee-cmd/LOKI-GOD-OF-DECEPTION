package com.nexus.loki;

import android.app.Activity;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.HashMap;
import java.util.Map;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class GameActivity extends Activity implements GLSurfaceView.Renderer {
    static { System.loadLibrary("loki_engine"); }

    private static final int ACT_ATTACK = 1;
    private static final int ACT_JUMP = 2;
    private static final int ACT_RUN = 3;
    private static final int ACT_CROUCH = 4;
    private static final int ACT_CLIMB = 5;
    private static final int ACT_EQUIP_DAGGER = 6;

    private final long startNanos = System.nanoTime();
    private GameView gameView;
    private ControlsView controls;
    private View menu;
    private View inventory;
    private boolean inventoryOpen;
    private boolean daggerEquipped;

    private static native void nativeInit(android.content.res.AssetManager assetManager);
    private static native void nativeResize(int w, int h);
    private static native void nativeRender(float time);
    private static native void nativeTouch(float dx, float dy);
    private static native void nativeMove(float x, float y);
    private static native void nativeAction(int action, int pressed);

    private static native void nativeNewSession();
    private static native int nativeHud(int i);

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        nativeNewSession();
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
        );

        FrameLayout root = new FrameLayout(this);
        gameView = new GameView();
        root.addView(gameView, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));

        controls = new ControlsView();
        controls.setVisibility(View.GONE);
        root.addView(controls, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));

        inventory = createInventory();
        inventory.setVisibility(View.GONE);
        root.addView(inventory, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));

        menu = createMenu();
        root.addView(menu, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));
        setContentView(root);
    }

    private View createMenu() {
        FrameLayout screen = new FrameLayout(this);
        screen.setBackgroundColor(Color.rgb(8, 7, 15));

        LinearLayout content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setGravity(Gravity.CENTER);
        content.setPadding(dp(28), dp(24), dp(28), dp(24));

        TextView title = new TextView(this);
        title.setText("LOKI");
        title.setTextColor(Color.rgb(235, 231, 242));
        title.setTextSize(46);
        title.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        title.setGravity(Gravity.CENTER);
        content.addView(title, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));

        TextView subtitle = new TextView(this);
        subtitle.setText("GOD OF DECEPTION");
        subtitle.setTextColor(Color.rgb(83, 205, 135));
        subtitle.setTextSize(13);
        subtitle.setLetterSpacing(0.24f);
        subtitle.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams subtitleParams = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        );
        subtitleParams.bottomMargin = dp(42);
        content.addView(subtitle, subtitleParams);

        Button play = new Button(this);
        play.setText("JOGAR");
        play.setTextColor(Color.WHITE);
        play.setTextSize(16);
        play.setAllCaps(false);
        play.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        GradientDrawable buttonBg = new GradientDrawable();
        buttonBg.setColor(Color.rgb(30, 112, 72));
        buttonBg.setCornerRadius(dp(8));
        buttonBg.setStroke(dp(1), Color.rgb(105, 218, 153));
        play.setBackground(buttonBg);
        play.setOnClickListener(v -> {
            menu.setVisibility(View.GONE);
            controls.setVisibility(View.VISIBLE);
            controls.requestFocus();
        });
        content.addView(play, new LinearLayout.LayoutParams(dp(220), dp(54)));

        screen.addView(content, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));

        TextView version = new TextView(this);
        version.setText("PRIMEIRA VERSÃO JOGÁVEL");
        version.setTextColor(Color.rgb(105, 99, 119));
        version.setTextSize(10);
        version.setGravity(Gravity.CENTER);
        screen.addView(version, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, dp(36), Gravity.BOTTOM
        ));
        return screen;
    }

    private View createInventory() {
        FrameLayout shade = new FrameLayout(this);
        shade.setBackgroundColor(0x99000000);
        shade.setOnClickListener(v -> toggleInventory(false));

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setClickable(true);
        panel.setPadding(dp(22), dp(18), dp(22), dp(18));
        panel.setBackgroundColor(Color.rgb(20, 24, 27));

        TextView heading = new TextView(this);
        heading.setText("INVENTÁRIO");
        heading.setTextColor(Color.rgb(115, 223, 157));
        heading.setTextSize(19);
        heading.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        panel.addView(heading);

        TextView items = new TextView(this);
        items.setText("ARMAS\n\n• Adaga élfica — modelo 3D com textura carregado no cenário\n• Espadas — 50 modelos recebidos; importação pendente\n\nEQUIPAMENTO\n• Armadura de Loki — modelo correto ainda não recebido");
        items.setTextColor(Color.rgb(220, 222, 226));
        items.setTextSize(14);
        items.setPadding(0, dp(18), 0, dp(18));
        panel.addView(items);

        Button equipDagger = new Button(this);
        equipDagger.setText(daggerEquipped ? "DESEQUIPAR ADAGA" : "EQUIPAR ADAGA");
        equipDagger.setAllCaps(false);
        equipDagger.setOnClickListener(v -> {
            daggerEquipped = !daggerEquipped;
            nativeAction(ACT_EQUIP_DAGGER, 1);
            equipDagger.setText(daggerEquipped ? "DESEQUIPAR ADAGA" : "EQUIPAR ADAGA");
            toggleInventory(false);
        });
        LinearLayout.LayoutParams equipParams = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, dp(48)
        );
        equipParams.bottomMargin = dp(8);
        panel.addView(equipDagger, equipParams);

        Button close = new Button(this);
        close.setText("FECHAR");
        close.setOnClickListener(v -> toggleInventory(false));
        panel.addView(close, new LinearLayout.LayoutParams(dp(150), dp(48)));

        FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(
            dp(330), FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.CENTER
        );
        shade.addView(panel, p);
        return shade;
    }

    private void toggleInventory(boolean open) {
        inventoryOpen = open;
        inventory.setVisibility(open ? View.VISIBLE : View.GONE);
    }

    private int dp(float value) {
        return (int)(value * getResources().getDisplayMetrics().density + 0.5f);
    }

    @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) { nativeInit(getAssets()); }
    @Override public void onSurfaceChanged(GL10 gl, int w, int h) { nativeResize(w, h); }
    @Override public void onDrawFrame(GL10 gl) {
        nativeRender((System.nanoTime() - startNanos) / 1_000_000_000.0f);
    }

    @Override protected void onPause() {
        if (controls != null) controls.releaseAll();
        if (gameView != null) gameView.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (gameView != null) gameView.onResume();
    }

    private final class GameView extends GLSurfaceView {
        GameView() {
            super(GameActivity.this);
            setEGLContextClientVersion(3);
            setRenderer(GameActivity.this);
            setRenderMode(RENDERMODE_CONTINUOUSLY);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            return true;
        }
    }

    private final class ControlsView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Map<Integer, Integer> heldButtons = new HashMap<>();
        private int joystickPointer = -1;
        private int cameraPointer = -1;
        private float joystickX, joystickY;
        private float lastCameraX, lastCameraY;
        private float centerX, centerY, radius;
        private float attackX, attackY, jumpX, jumpY, dodgeX, dodgeY, magicX, magicY, runX, runY, crouchX, crouchY, climbX, climbY, bagX, bagY;
        private float buttonRadius;
        private final float density;

        ControlsView() {
            super(GameActivity.this);
            density = getResources().getDisplayMetrics().density;
            setLayerType(View.LAYER_TYPE_HARDWARE, null);
            setFocusable(true);
        }

        private float d(float v) { return v * density; }

        private void layoutControls() {
            centerX = d(91);
            centerY = getHeight() - d(96);
            radius = d(62);
            attackX = getWidth() - d(145); attackY = getHeight() - d(88);
            jumpX = getWidth() - d(72); jumpY = getHeight() - d(145);
            runX = getWidth() - d(218); runY = getHeight() - d(66);
            crouchX = getWidth() - d(70); crouchY = getHeight() - d(55);
            climbX = getWidth() - d(146); climbY = getHeight() - d(164);
            bagX = getWidth() - d(46); bagY = d(48);
            dodgeX = getWidth() - d(218); dodgeY = getHeight() - d(132);
            magicX = getWidth() - d(72); magicY = getHeight() - d(215);
            buttonRadius = d(27);
        }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            layoutControls();
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0x33202020);
            c.drawCircle(centerX, centerY, radius, paint);
            paint.setColor(0x66b9d8c5);
            c.drawCircle(centerX + joystickX * d(35), centerY + joystickY * d(35), d(24), paint);
            drawButton(c, attackX, attackY, "SOCO", 0xAA9A3B35);
            drawButton(c, jumpX, jumpY, "PULO", 0xAA367A55);
            drawButton(c, runX, runY, "CORRER", 0xAA58606A);
            drawButton(c, crouchX, crouchY, "AGACH.", 0xAA58606A);
            drawButton(c, climbX, climbY, "ESCALAR", 0xAA506B88);
            drawButton(c, dodgeX, dodgeY, "ESQUIVA", 0xAA6A5A30);
            drawButton(c, magicX, magicY, "MAGIA", 0xAA2E7D4F);
            paint.setColor(0xFFB03A36); c.drawRect(d(20), d(20), d(20) + d(2) * nativeHud(0), d(32), paint);
            paint.setColor(0xFF3FBF77); c.drawRect(d(20), d(38), d(20) + d(2) * nativeHud(1), d(46), paint);
            paint.setColor(Color.WHITE); paint.setTextAlign(Paint.Align.LEFT); paint.setTextSize(d(13));
            int w = nativeHud(2), left = nativeHud(3);
            c.drawText(left == 0 && w >= 4 ? "VITÓRIA!" : (w == 4 ? "CHEFE" : "ONDA " + w + "/3  •  inimigos: " + left), d(20), d(66), paint);
            postInvalidateDelayed(100);
            paint.setColor(0xCC203B30);
            c.drawCircle(bagX, bagY, d(22), paint);
            paint.setColor(Color.WHITE);
            paint.setTextAlign(Paint.Align.CENTER);
            paint.setTypeface(Typeface.DEFAULT_BOLD);
            paint.setTextSize(d(12));
            c.drawText("BOLSA", bagX, bagY + d(4), paint);
        }

        private void drawButton(Canvas c, float x, float y, String label, int color) {
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(color);
            c.drawCircle(x, y, buttonRadius, paint);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(d(1.5f));
            paint.setColor(0x99FFFFFF);
            c.drawCircle(x, y, buttonRadius, paint);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(Color.WHITE);
            paint.setTextAlign(Paint.Align.CENTER);
            paint.setTypeface(Typeface.DEFAULT_BOLD);
            paint.setTextSize(d(label.length() > 5 ? 8 : 10));
            c.drawText(label, x, y + d(3), paint);
        }

        private int buttonAt(float x, float y) {
            if (inside(x, y, attackX, attackY, buttonRadius + d(7))) return ACT_ATTACK;
            if (inside(x, y, jumpX, jumpY, buttonRadius + d(7))) return ACT_JUMP;
            if (inside(x, y, runX, runY, buttonRadius + d(7))) return ACT_RUN;
            if (inside(x, y, crouchX, crouchY, buttonRadius + d(7))) return ACT_CROUCH;
            if (inside(x, y, climbX, climbY, buttonRadius + d(7))) return ACT_CLIMB;
            if (inside(x, y, dodgeX, dodgeY, buttonRadius + d(7))) return 7;
            if (inside(x, y, magicX, magicY, buttonRadius + d(7))) return 8;
            return 0;
        }

        private boolean inside(float x, float y, float cx, float cy, float r) {
            float dx = x - cx, dy = y - cy;
            return dx * dx + dy * dy <= r * r;
        }

        private void updateJoystick(float x, float y) {
            float dx = (x - centerX) / radius;
            float dy = (y - centerY) / radius;
            float len = (float)Math.sqrt(dx * dx + dy * dy);
            if (len > 1f) { dx /= len; dy /= len; }
            joystickX = dx;
            joystickY = dy;
            nativeMove(joystickX, -joystickY);
            invalidate();
        }

        private void releasePointer(int id) {
            if (id == joystickPointer) {
                joystickPointer = -1;
                joystickX = joystickY = 0;
                nativeMove(0, 0);
                invalidate();
            }
            if (id == cameraPointer) cameraPointer = -1;
            Integer action = heldButtons.remove(id);
            if (action != null && (action == ACT_RUN || action == ACT_CROUCH || action == ACT_CLIMB)) {
                nativeAction(action, 0);
            }
        }

        void releaseAll() {
            for (Integer action : heldButtons.values()) {
                if (action == ACT_RUN || action == ACT_CROUCH || action == ACT_CLIMB) nativeAction(action, 0);
            }
            heldButtons.clear();
            joystickPointer = cameraPointer = -1;
            joystickX = joystickY = 0;
            nativeMove(0, 0);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            layoutControls();
            int action = event.getActionMasked();
            int index = event.getActionIndex();
            int id = event.getPointerId(index);
            float x = event.getX(index), y = event.getY(index);

            if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN) {
                if (inside(x, y, bagX, bagY, d(30))) {
                    toggleInventory(!inventoryOpen);
                    return true;
                }
                int button = buttonAt(x, y);
                if (button != 0) {
                    if (button == ACT_ATTACK || button == ACT_JUMP || button >= 7) {
                        nativeAction(button, 1);
                    } else {
                        heldButtons.put(id, button);
                        nativeAction(button, 1);
                    }
                    return true;
                }
                if (x < getWidth() * 0.40f && y > getHeight() * 0.38f && joystickPointer == -1) {
                    joystickPointer = id;
                    updateJoystick(x, y);
                    return true;
                }
                if (cameraPointer == -1) {
                    cameraPointer = id;
                    lastCameraX = x;
                    lastCameraY = y;
                    return true;
                }
                return true;
            }

            if (action == MotionEvent.ACTION_MOVE) {
                for (int i = 0; i < event.getPointerCount(); i++) {
                    int pointerId = event.getPointerId(i);
                    float px = event.getX(i), py = event.getY(i);
                    if (pointerId == joystickPointer) {
                        updateJoystick(px, py);
                    } else if (pointerId == cameraPointer) {
                        float dx = (px - lastCameraX) / Math.max(1f, getWidth());
                        float dy = (py - lastCameraY) / Math.max(1f, getHeight());
                        nativeTouch(dx, dy);
                        lastCameraX = px;
                        lastCameraY = py;
                    }
                }
                return true;
            }

            if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP || action == MotionEvent.ACTION_CANCEL) {
                if (action == MotionEvent.ACTION_CANCEL) releaseAll();
                else releasePointer(id);
                return true;
            }
            return true;
        }
    }
}
