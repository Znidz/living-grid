package com.znidz.livinggrid;

import android.os.Bundle;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;

/** The only Java of the app: full screen, whichever way the device is held. Everything else is in C (src). */
public class GridActivity extends SDLActivity {
    @Override protected String[] getLibraries() { return new String[] { "SDL2", "main" }; }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        WindowManager.LayoutParams p = getWindow().getAttributes();
        p.preferredRefreshRate = 60f;
        if (android.os.Build.VERSION.SDK_INT >= 28) p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        getWindow().setAttributes(p);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    @Override public void onWindowFocusChanged(boolean f) {
        super.onWindowFocusChanged(f);
        if (f) getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN);
    }

    /* Back always opens and shuts the menu. SDL takes a television's remote for a game controller and its Back for the B button, which freezes the picture. */
    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        if (e.getKeyCode() != KeyEvent.KEYCODE_BACK || mBrokenLibraries) return super.dispatchKeyEvent(e);
        if (e.getAction() == KeyEvent.ACTION_DOWN) onNativeKeyDown(KeyEvent.KEYCODE_BACK); else if (e.getAction() == KeyEvent.ACTION_UP) onNativeKeyUp(KeyEvent.KEYCODE_BACK);
        return true;
    }

    /* Called by the C side: what the menu should show beside UPDATE, after doing it if it was pressed. */
    public String update(boolean pressed) { if (pressed) Update.press(this); return Update.says(); }

    /* SDL would turn the screen as its window likes; we leave that to the person holding it. */
    @Override public void setOrientationBis(int w, int h, boolean resizable, String hint) { }

    /* The C side does not expect to be started twice in one process. */
    @Override protected void onDestroy() { boolean over = isFinishing(); super.onDestroy(); if (over) System.exit(0); }
}
