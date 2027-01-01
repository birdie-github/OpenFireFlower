package io.github.birdie.openfireflower;

import android.app.Activity;
import android.app.AlertDialog;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.Choreographer;
import android.view.SurfaceHolder;
import android.widget.Toast;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class MainActivity extends Activity {
    static { System.loadLibrary("fireflower_android"); }

    private static native long create();
    private static native void surface(long handle);
    private static native void draw(long handle, int width, int height, double seconds,
                                    int scene, boolean replay, boolean low, boolean hold, boolean ghosts);
    private static native void destroy(long handle);

    private final String[] scenes = {"Automatic show", "Sphere", "Ring", "Band",
                                     "Carriers", "Glitter", "Comet"};
    private Sky sky;
    private boolean resumed, paused, low, hold, failed;
    private boolean ghosts = true;
    private int scene;
    private AlertDialog dialog;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        sky = new Sky();
        sky.setContentDescription("Fireworks. Tap for playback controls.");
        sky.setOnClickListener(v -> controls());
        setContentView(sky);
    }

    private void controls() {
        if (dialog != null && dialog.isShowing()) return;
        String[] actions = {paused ? "Resume" : "Pause", "Replay", "Scene: " + scenes[scene],
                hold ? "Release camera" : "Hold camera", low ? "Use Medium detail" : "Use Low detail",
                ghosts ? "Disable lens ghosts" : "Enable lens ghosts", "Exit"};
        dialog = new AlertDialog.Builder(this).setTitle("OpenFireFlower")
                .setItems(actions, (d, which) -> {
                    switch (which) {
                        case 0: paused = !paused; break;
                        case 1: restart(); return;
                        case 2:
                            dialog = new AlertDialog.Builder(this).setTitle("Scene")
                                    .setItems(scenes, (menu, choice) -> {
                                        scene = choice;
                                        restart();
                                    }).show();
                            return;
                        case 3: hold = !hold; break;
                        case 4: low = !low; restart(); return;
                        case 5: ghosts = !ghosts; break;
                        case 6: finish(); return;
                    }
                    sky.update(false);
                }).show();
    }

    private void restart() {
        paused = hold = false;
        sky.update(true);
    }

    @Override protected void onResume() {
        super.onResume();
        sky.onResume();
        resumed = true;
        sky.schedule();
    }

    @Override protected void onPause() {
        resumed = false;
        sky.schedule();
        sky.onPause();
        super.onPause();
    }

    @Override protected void onDestroy() {
        if (dialog != null) dialog.dismiss();
        super.onDestroy();
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (sky != null) sky.schedule();
    }

    private final class Sky extends GLSurfaceView implements GLSurfaceView.Renderer,
            Choreographer.FrameCallback {
        private final Choreographer clock = Choreographer.getInstance();
        private boolean available;

        // Only the GL thread touches these fields until super.onDetachedFromWindow joins it.
        private long handle, last;
        private int width, height, selected;
        private boolean replay, reduced, fixed, reflections = true, stopped;

        Sky() {
            super(MainActivity.this);
            setEGLContextClientVersion(3);
            setEGLConfigChooser(8, 8, 8, 0, 0, 0);
            setRenderer(this);
            setRenderMode(RENDERMODE_WHEN_DIRTY);
        }

        private boolean running() {
            return resumed && available && hasWindowFocus() && getWindowVisibility() == VISIBLE && isShown() && !paused && !failed;
        }

        void schedule() {
            clock.removeFrameCallback(this);
            queueEvent(() -> last = 0);
            if (running()) clock.postFrameCallback(this);
        }

        @Override public void doFrame(long frameTimeNanos) {
            if (!running()) return;
            requestRender();
            clock.postFrameCallback(this);
        }

        void update(boolean restart) {
            final int choice = scene;
            final boolean freeze = paused, detail = low, lock = hold, lens = ghosts;
            queueEvent(() -> {
                selected = choice;
                replay |= restart;
                stopped = freeze;
                reduced = detail;
                fixed = lock;
                reflections = lens;
                last = 0;
            });
            requestRender();
            schedule();
        }

        @Override public void surfaceCreated(SurfaceHolder holder) {
            super.surfaceCreated(holder);
            available = true;
            schedule();
        }

        @Override public void surfaceDestroyed(SurfaceHolder holder) {
            available = false;
            schedule();
            super.surfaceDestroyed(holder);
        }

        @Override protected void onWindowVisibilityChanged(int visibility) {
            super.onWindowVisibilityChanged(visibility);
            if (available) schedule();
        }

        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            try {
                if (handle == 0) handle = create();
                surface(handle);
                last = 0;
            } catch (IllegalStateException error) {
                fail(error);
            }
        }

        @Override public void onSurfaceChanged(GL10 gl, int w, int h) {
            width = w;
            height = h;
            last = 0;
        }

        @Override public void onDrawFrame(GL10 gl) {
            if (handle == 0) return;
            long now = System.nanoTime();
            double elapsed = stopped || last == 0 ? 0 : (now - last) * 1e-9;
            last = now;
            try {
                MainActivity.draw(handle, width, height, elapsed, selected, replay, reduced, fixed, reflections);
                replay = false;
            } catch (IllegalStateException error) {
                fail(error);
            }
        }

        private void fail(IllegalStateException error) {
            android.util.Log.e("OpenFireFlower", "Renderer failed", error);
            runOnUiThread(() -> {
                failed = true;
                schedule();
                Toast.makeText(MainActivity.this, "OpenGL ES 3 rendering failed", Toast.LENGTH_LONG).show();
                finish();
            });
        }

        @Override protected void onDetachedFromWindow() {
            clock.removeFrameCallback(this);
            super.onDetachedFromWindow();
            destroy(handle);
            handle = 0;
        }
    }
}
