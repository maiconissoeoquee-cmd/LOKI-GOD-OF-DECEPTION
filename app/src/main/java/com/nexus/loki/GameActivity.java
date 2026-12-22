package com.nexus.loki;

import android.app.Activity;
import android.graphics.Color;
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
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class GameActivity extends Activity implements GLSurfaceView.Renderer {
    static { System.loadLibrary("loki_engine"); }

    private GameView gameView;
    private View menu;

    private static native void nativeInit();
    private static native void nativeResize(int w, int h);
    private static native void nativeRender(float time);
    private static native void nativeTouch(float dx, float dy);

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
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
        title.setTextColor(Color.rgb(226, 220, 238));
        title.setTextSize(42);
        title.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        title.setGravity(Gravity.CENTER);
        content.addView(title, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ));

        TextView subtitle = new TextView(this);
        subtitle.setText("GOD OF DECEPTION");
        subtitle.setTextColor(Color.rgb(83, 190, 126));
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
        play.setOnClickListener(v -> menu.setVisibility(View.GONE));
        content.addView(play, new LinearLayout.LayoutParams(dp(220), dp(54)));

        screen.addView(content, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT,
            FrameLayout.LayoutParams.MATCH_PARENT
        ));

        TextView version = new TextView(this);
        version.setText("PROTÓTIPO");
        version.setTextColor(Color.rgb(105, 99, 119));
        version.setTextSize(10);
        version.setGravity(Gravity.CENTER);
        screen.addView(version, new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.MATCH_PARENT, dp(36), Gravity.BOTTOM
        ));
        return screen;
    }

    private int dp(float value) {
        return (int)(value * getResources().getDisplayMetrics().density + 0.5f);
    }

    @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) { nativeInit(); }
    @Override public void onSurfaceChanged(GL10 gl, int w, int h) { nativeResize(w, h); }
    @Override public void onDrawFrame(GL10 gl) {
        nativeRender((System.nanoTime() % 10000000000L) / 1000000000.0f);
    }

    @Override protected void onPause() {
        if (gameView != null) gameView.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (gameView != null) gameView.onResume();
    }

    private final class GameView extends GLSurfaceView {
        float x, y;
        GameView() {
            super(GameActivity.this);
            setEGLContextClientVersion(3);
            setRenderer(GameActivity.this);
            setRenderMode(RENDERMODE_CONTINUOUSLY);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (e.getAction() == MotionEvent.ACTION_DOWN) {
                x = e.getX(); y = e.getY(); return true;
            }
            if (e.getAction() == MotionEvent.ACTION_MOVE) {
                float dx = (e.getX() - x) / Math.max(1, getWidth());
                float dy = (e.getY() - y) / Math.max(1, getHeight());
                nativeTouch(dx, dy);
                x = e.getX(); y = e.getY(); return true;
            }
            return true;
        }
    }
}
