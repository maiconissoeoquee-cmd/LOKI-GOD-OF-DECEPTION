package com.nexus.loki;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class GameActivity extends Activity implements GLSurfaceView.Renderer {
    static { System.loadLibrary("loki_engine"); }
    private GameView view;
    private static native void nativeInit();
    private static native void nativeResize(int w,int h);
    private static native void nativeRender(float time);
    private static native void nativeTouch(float dx,float dy);
    @Override public void onCreate(Bundle state){ super.onCreate(state); getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); getWindow().getDecorView().setSystemUiVisibility(5894|1024|512); view=new GameView(); setContentView(view); }
    @Override public void onSurfaceCreated(GL10 gl,EGLConfig config){ nativeInit(); }
    @Override public void onSurfaceChanged(GL10 gl,int w,int h){ nativeResize(w,h); }
    @Override public void onDrawFrame(GL10 gl){ nativeRender((System.nanoTime()%10000000000L)/1000000000.0f); }
    @Override protected void onPause(){ if(view!=null)view.onPause(); super.onPause(); }
    @Override protected void onResume(){ super.onResume(); if(view!=null)view.onResume(); }
    private final class GameView extends GLSurfaceView {
        float x,y;
        GameView(){ super(GameActivity.this); setEGLContextClientVersion(3); setRenderer(GameActivity.this); setRenderMode(RENDERMODE_CONTINUOUSLY); }
        @Override public boolean onTouchEvent(MotionEvent e){ if(e.getAction()==MotionEvent.ACTION_DOWN){x=e.getX();y=e.getY();return true;} if(e.getAction()==MotionEvent.ACTION_MOVE){float dx=(e.getX()-x)/Math.max(1,getWidth());float dy=(e.getY()-y)/Math.max(1,getHeight());nativeTouch(dx,dy);x=e.getX();y=e.getY();return true;} return true; }
    }
}
