package com.example.xhh;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.graphics.Insets;
import android.graphics.Rect;
import android.os.*;
import android.provider.Settings;
import android.text.*;
import android.view.*;
import android.view.inputmethod.*;
import android.widget.*;
import java.util.*;
/** 安卓的壳：一块铺满屏幕的画布、触点、挖孔和手势条让开多少、返回键、系统键盘、切后台。游戏自己的主线程是另一条（装载本地库的那条），这里只收了往里递 */
public class Sea extends Activity implements SurfaceHolder.Callback2, View.OnApplyWindowInsetsListener {
    static boolean up;static Sea now;Hold hold;Pad pad;SurfaceView pane;Pen pen;FrameLayout all;
    static native void start(String lib, String files, String cache, String apk, String[] env);
    static native void pane(Surface s, int w, int h);static native void screen(float scale, float hz);static native void edges(float l, float t, float r, float b);
    static native void touch(int kind, int finger, int n, int[] id, float[] x, float[] y, float force, double t);
    static native void words(String s, int a, int b, int m, int n);static native void penned(String what);static native void keyboard(int height, int done);static native void active(int on);static native void away(int on);static native void keep();static native void back();
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);now = this;hold = new Hold(this);pad = new Pad(this);setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        Window w = getWindow();w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);w.setDecorFitsSystemWindows(false);w.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);
        WindowManager.LayoutParams p = w.getAttributes();p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;w.setAttributes(p);
        all = new FrameLayout(this);all.setBackgroundColor(0xff000000);pen = new Pen(this);all.addView(pen, new FrameLayout.LayoutParams(2, 2));pane = new SurfaceView(this);all.addView(pane);setContentView(all);
        pane.getHolder().addCallback(this);all.setOnApplyWindowInsetsListener(this);bare();
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, Sea::back);
        if (!up) {
            up = true;final String lib = getApplicationInfo().nativeLibraryDir, files = getFilesDir().getPath(), cache = getCacheDir().getPath(), apk = getApplicationInfo().sourceDir;
            final ArrayList<String> env = new ArrayList<>();final Bundle x = getIntent().getExtras();
            if (x != null && 0 != (getApplicationInfo().flags & 2)) for (String k : x.keySet()) env.add(k + "=" + x.get(k));      // 测试包才收：adb shell am start … --es 名字 值
            if (Settings.Global.getFloat(getContentResolver(), Settings.Global.TRANSITION_ANIMATION_SCALE, 1) == 0) env.add("CALM=1");      // 系统里关了动画：头一回替玩家开“少晃”
            try {env.add("APP_VERSION=" + getPackageManager().getPackageInfo(getPackageName(), 0).versionName);} catch (Exception e) {}
            // 栈开大：原程序和画面都有吃栈的函数，安卓默认只给 1 兆
            new Thread(null, () -> {System.loadLibrary("voyage");start(lib, files, cache, apk, env.toArray(new String[0]));}, "游戏", 64 << 20).start();
        }
        if (b == null) hold.intent(getIntent());
    }
    @Override protected void onNewIntent(Intent i) {super.onNewIntent(i);hold.intent(i);}
    @Override protected void onActivityResult(int q, int r, Intent d) {super.onActivityResult(q, r, d);hold.result(q, r == RESULT_OK ? d : null);}
    static final class Gate {static volatile boolean open;static final ArrayDeque<Runnable> late = new ArrayDeque<>();}
    /** 本地库装好以前来的消息先排着 */
    static synchronized void tell(Runnable r) {if (Gate.open) r.run();else Gate.late.add(r);}
    static synchronized void opened() {Gate.open = true;while (!Gate.late.isEmpty()) Gate.late.poll().run();}
    static void ready() {now.runOnUiThread(Sea::opened);}          // 本地库里叫
    void bare() {WindowInsetsController c = getWindow().getInsetsController();if (c == null) return;c.hide(WindowInsets.Type.systemBars());c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);}
    @Override public void onWindowFocusChanged(boolean on) {super.onWindowFocusChanged(on);if (on) bare();else pad.idle();tell(() -> active(on ? 1 : 0));}
    @Override protected void onDestroy() {super.onDestroy();pad.m.unregisterInputDeviceListener(pad);}
    @Override public boolean dispatchKeyEvent(KeyEvent e) {return pad.key(e) || super.dispatchKeyEvent(e);}
    @Override public boolean dispatchGenericMotionEvent(MotionEvent e) {return pad.move(e) || super.dispatchGenericMotionEvent(e);}
    @Override protected void onPause() {super.onPause();tell(() -> keep());}         // onStop 要等收场动画走完，模拟器上两秒多，这当口被划掉就白玩了：一离手先存一份
    @Override protected void onStop() {super.onStop();tell(() -> away(1));}          // 回来前存好档，本地那头存完才放行
    @Override protected void onStart() {super.onStart();tell(() -> away(0));}
    @Override public WindowInsets onApplyWindowInsets(View v, WindowInsets i) {
        final Insets e = i.getInsets(WindowInsets.Type.displayCutout() | WindowInsets.Type.mandatorySystemGestures()), k = i.getInsets(WindowInsets.Type.ime());int l = e.left, r = e.right;
        for (int q : new int[]{RoundedCorner.POSITION_TOP_LEFT, RoundedCorner.POSITION_TOP_RIGHT}) {RoundedCorner c = i.getRoundedCorner(q);if (c != null) {l = Math.max(l, c.getRadius() * 3 / 10);r = Math.max(r, c.getRadius() * 3 / 10);}}      // 圆角啃掉的那点也让开
        final int left = l, right = r;tell(() -> {edges(left, 0, right, e.bottom);keyboard(k.bottom, 0);});return WindowInsets.CONSUMED;
    }
    @Override public void surfaceCreated(SurfaceHolder h) {}
    @Override public void surfaceChanged(SurfaceHolder h, int f, int w, int t) {if (w < t) return;Display d = getDisplay();final float k = getResources().getDisplayMetrics().density, hz = d.getRefreshRate();final Surface s = h.getSurface();s.setFrameRate(60, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);tell(() -> {screen(k, hz);pane(s, w, t);});}
    @Override public void onConfigurationChanged(android.content.res.Configuration c) {super.onConfigurationChanged(c);final float k = getResources().getDisplayMetrics().density, hz = getDisplay().getRefreshRate();tell(() -> screen(k, hz));}
    @Override public void surfaceDestroyed(SurfaceHolder h) {tell(() -> pane(null, 0, 0));}
    @Override public void surfaceRedrawNeeded(SurfaceHolder h) {}
    final int[] id = new int[10];final float[] x = new float[10], y = new float[10];
    @Override public boolean dispatchTouchEvent(MotionEvent e) {
        if (!Gate.open) return true;final int a = e.getActionMasked(), kind = a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN ? 1 : a == MotionEvent.ACTION_MOVE ? 2 : a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP ? 3 : a == MotionEvent.ACTION_CANCEL ? 5 : 0;if (kind == 0) return true;
        final int n = Math.min(10, e.getPointerCount()), at = Math.min(e.getActionIndex(), n - 1);final int f = e.getPointerId(at);
        for (int h = kind == 2 ? 0 : e.getHistorySize(); h < e.getHistorySize(); h++) {for (int i = 0; i < n; i++) {id[i] = e.getPointerId(i);x[i] = e.getHistoricalX(i, h);y[i] = e.getHistoricalY(i, h);}touch(2, f, n, id, x, y, 0, e.getHistoricalEventTime(h) * 1e-3);}
        for (int i = 0; i < n; i++) {id[i] = e.getPointerId(i);x[i] = e.getX(i);y[i] = e.getY(i);}touch(kind, f, n, id, x, y, e.getPressure(at), e.getEventTime() * 1e-3);return true;
    }
    // ---------- 本地那头叫的 ----------
    static void type(boolean on, String s, int a, int b, int seen) {final Sea m = now;m.runOnUiThread(() -> m.pen.open(on, s, a, b, seen));}
    /** 右边那一条先不当返回：海图上收起来的纸要能从那儿往里拉。四个数是屏幕的几分之几，全 0 是还回去。系统一条边最多肯让 200dp 高，从上头量，折角在那儿 */
    static void shy(float l, float t, float r, float b) {
        now.runOnUiThread(() -> {final View v = now.all;final int w = v.getWidth(), h = v.getHeight(), top = (int) (t * h);final Rect q = new Rect((int) (l * w), top, (int) (r * w), Math.min((int) (b * h), top + (int) (200 * now.getResources().getDisplayMetrics().density)));v.setSystemGestureExclusionRects(q.isEmpty() ? List.of() : List.of(q));});
    }
    static void buzz(int k) {final Vibrator v = now.getSystemService(Vibrator.class);if (v != null && v.hasVibrator()) v.vibrate(VibrationEffect.createPredefined(k == 0 ? VibrationEffect.EFFECT_TICK : k == 2 ? VibrationEffect.EFFECT_HEAVY_CLICK : VibrationEffect.EFFECT_CLICK));}
    static native void brought(int what, int fd, long size, boolean drop, String name);
    static native void hunt(String root, boolean aloud);static native void kept(String name, boolean ok);
    static void choose(int what) {now.runOnUiThread(() -> now.hold.choose(what));}
    static void fetch(String uri) {now.hold.take(Hold.FILE, uri.startsWith("/") ? android.net.Uri.fromFile(new java.io.File(uri)) : android.net.Uri.parse(uri), true, 0);}
    static void keep(String file, String name) {now.hold.keep(file, name);}
    static native void pictured(boolean ok);
    static void picture(String file) {now.hold.picture(file);}
    static void share(String file, String title) {now.runOnUiThread(() -> now.hold.share(file, title));}
    static native void answered(int k);static native String[] stale(String[] names);
    static void ask(String words, String[] picks) {now.runOnUiThread(() -> now.hold.ask(words, picks));}
    static native void sorry(int k);
    static void unfit(boolean old) {now.runOnUiThread(() -> now.hold.unfit(old));}
    static void reopen() {now.runOnUiThread(() -> now.hold.reopen());}
    static void say(String s) {now.runOnUiThread(() -> Toast.makeText(now, s, Toast.LENGTH_LONG).show());}
    static native void looked(byte[] body, String why);
    /** 有没有新版：取官网那一份小文件。五秒没回就算了；只发一个普通的 GET，不带机型和版本 */
    static void look(String url, String agent) {
        new Thread(() -> {
            byte[] got = null;String why = "";final long t0 = SystemClock.elapsedRealtime();java.net.HttpURLConnection c = null;
            try {
                c = (java.net.HttpURLConnection) new java.net.URL(url).openConnection();c.setConnectTimeout(5000);c.setReadTimeout(5000);c.setUseCaches(false);c.setRequestProperty("User-Agent", agent);
                final int k = c.getResponseCode();if (k != 200) why = "回的是 " + k;
                else try (java.io.InputStream i = c.getInputStream()) {
                    final java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream();final byte[] b = new byte[4096];for (int n; (n = i.read(b)) > 0 && o.size() <= 65536 && SystemClock.elapsedRealtime() - t0 < 5000; ) o.write(b, 0, n);
                    if (SystemClock.elapsedRealtime() - t0 >= 5000) why = "太慢";else if (o.size() > 65536) why = "太大";else got = o.toByteArray();
                }
            } catch (Exception e) {why = e.toString();} finally {if (c != null) c.disconnect();}
            looked(got, why);
        }).start();
    }
    static void site(String url) {now.runOnUiThread(() -> {try {now.startActivity(new Intent(Intent.ACTION_VIEW, android.net.Uri.parse(url)));} catch (Exception e) {Toast.makeText(now, "没有找到浏览器，请自己打开 example.com", Toast.LENGTH_LONG).show();}});}
    static void leave() {now.runOnUiThread(() -> now.moveTaskToBack(true));}
    /** 看不见的输入框：候选词、选区、拼音都归系统管，变了就把整句递进去，字由游戏自己画 */
    static final class Pen extends EditText {
        boolean mute = true;int said = 0;                  // 递进去几回了：那头改字时带着它看到第几回，落后了就不理，不然打得快会盖掉后面的字
        Pen(Context c) {
            super(c);setSingleLine();setImeOptions(EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_EXTRACT_UI);setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);setAlpha(0);setBackground(null);
            addTextChangedListener(new TextWatcher() {public void beforeTextChanged(CharSequence s, int a, int b, int c) {} public void onTextChanged(CharSequence s, int a, int b, int c) {} public void afterTextChanged(Editable e) {told();}});
            setOnEditorActionListener((v, a, e) -> {penned("按了完成键 " + a + (e == null ? "" : "，按键 " + e.getKeyCode()));report();keyboard(0, 1);return true;});
        }
        @Override protected void onSelectionChanged(int a, int b) {told();}
        boolean due = false;                              // 有一笔等着报。输入法改一个字常分几步：先放字，再标哪一截是没选定的拼音。等它这几步走完再报，不然报出去的是半截的
        void told() {if (mute || !Gate.open || due) return;due = true;post(this::report);}
        void report() {
            if (!due) return;due = false;if (mute || !Gate.open) return;final Editable e = getText();said++;words(e.toString(), getSelectionStart(), getSelectionEnd(), BaseInputConnection.getComposingSpanStart(e), BaseInputConnection.getComposingSpanEnd(e));
        }
        void open(boolean on, String s, int a, int b, int seen) {
            if (on && !mute && (due || seen != said)) {penned("游戏改的那一笔落后了，不理：" + seen + "/" + said);return;}
            final InputMethodManager m = getContext().getSystemService(InputMethodManager.class);mute = true;
            if (!on) {clearFocus();m.hideSoftInputFromWindow(getWindowToken(), 0);return;}
            if (!getText().toString().equals(s)) setText(s);setSelection(Math.min(a, length()), Math.min(b, length()));if (!hasFocus()) penned("开写，输入法 " + android.provider.Settings.Secure.getString(getContext().getContentResolver(), android.provider.Settings.Secure.DEFAULT_INPUT_METHOD));mute = false;if (!hasFocus()) requestFocus();m.showSoftInput(this, 0);
        }
    }
}
