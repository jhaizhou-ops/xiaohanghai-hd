package com.example.xhh;
import android.content.Context;
import android.hardware.input.InputManager;
import android.os.*;
import android.view.*;
/** 手柄：系统的按键和摇杆消息收成一份“眼下按着什么、摇杆在哪”，变了就递进去（port/gpu/odds.mm 的 pad_state）。掌机机身自带的开机就在，和插上、连上的一样认 */
final class Pad implements InputManager.InputDeviceListener {
    static native void pad(int make, int down, float lx, float ly, float rx, float ry, float lt, float rt);      // make：-1 没有手柄了，0 一般的，1 任天堂，2 索尼
    // 次序照苹果 GCExtendedGamepad 的十二个钮，再接十字键上下左右
    static final int[] KEYS = {KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2,
        KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_BUTTON_SELECT, KeyEvent.KEYCODE_BUTTON_THUMBL, KeyEvent.KEYCODE_BUTTON_THUMBR, KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT};
    static final float STILL = .15f;                        // 摇杆的死区，机器自己报得更大就听它的
    final InputManager m;int keys, hat, make = -1;final float[] a = new float[6];
    Pad(Context c) {m = c.getSystemService(InputManager.class);m.registerInputDeviceListener(this, new Handler(Looper.getMainLooper()));look();}
    static boolean from(int s) {return (s & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD || (s & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;}
    static int maker(InputDevice d) {final int v = d == null ? 0 : d.getVendorId();return v == 0x057e ? 1 : v == 0x054c ? 2 : 0;}
    /** 眼下有没有手柄。有的手机把指纹、侧键也报成手柄，所以光在不算数，动了才切提示（main/app/input.m） */
    void look() {int k = -1;for (int id : m.getInputDeviceIds()) {final InputDevice d = m.getInputDevice(id);if (d != null && d.isEnabled() && !d.isVirtual() && from(d.getSources())) k = Math.max(k, maker(d));}drop();make = k;send();}
    @Override public void onInputDeviceAdded(int id) {look();}
    @Override public void onInputDeviceRemoved(int id) {look();}
    @Override public void onInputDeviceChanged(int id) {}
    void drop() {keys = hat = 0;java.util.Arrays.fill(a, 0);}
    void idle() {drop();if (make >= 0) send();}              // 切出去：松开所有钮
    void send() {final int k = make, d = keys | hat;final float[] v = a.clone();Sea.tell(() -> pad(k, d, v[0], v[1], v[2], v[3], v[4], v[5]));}
    /** 回真：这一下是手柄的，收下了。不收的话系统会拿 B 再补一下返回键，退到桌面去 */
    boolean key(KeyEvent e) {
        final int c = e.getKeyCode();final boolean pad = from(e.getSource());if (!pad && !KeyEvent.isGamepadButton(c)) return false;
        if (make < 0 || maker(e.getDevice()) != make) make = maker(e.getDevice());
        int k = -1;for (int i = 0; i < KEYS.length; i++) if (KEYS[i] == c) k = i;if (c == KeyEvent.KEYCODE_DPAD_CENTER) k = 0;if (k < 0) return KeyEvent.isGamepadButton(c);
        // 系统按位置报任天堂的：右边那颗印着 A，报的却是 B（系统自带的键位表写明的）。印着什么就算什么，换回来。别家报的就是印的
        if (make == 1 && k < 4) k ^= 1;
        if (e.getAction() == KeyEvent.ACTION_DOWN) {if (e.getRepeatCount() > 0) return true;keys |= 1 << k;} else keys &= ~(1 << k);send();return true;
    }
    static float axis(MotionEvent e, int x) {final InputDevice d = e.getDevice();final InputDevice.MotionRange r = d == null ? null : d.getMotionRange(x, e.getSource());final float v = e.getAxisValue(x);return Float.isNaN(v) ? 0 : r == null || r.getMax() <= 0 ? v : Math.max(-1, Math.min(1, v / r.getMax()));}
    static boolean has(MotionEvent e, int x) {final InputDevice d = e.getDevice();return d != null && d.getMotionRange(x, e.getSource()) != null;}
    void stick(int at, MotionEvent e, int x, int y) {
        final InputDevice d = e.getDevice();final InputDevice.MotionRange r = d == null ? null : d.getMotionRange(x, e.getSource());final float still = Math.min(.5f, Math.max(STILL, r == null ? 0 : r.getFlat()));
        final float u = axis(e, x), v = -axis(e, y), n = (float) Math.hypot(u, v), k = n <= still ? 0 : Math.min(1, (n - still) / (1 - still)) / n;a[at] = u * k;a[at + 1] = v * k;      // 系统的 y 朝下是正，苹果的朝上是正
    }
    boolean move(MotionEvent e) {
        if ((e.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK || e.getActionMasked() != MotionEvent.ACTION_MOVE) return false;if (make < 0 || maker(e.getDevice()) != make) make = maker(e.getDevice());
        stick(0, e, MotionEvent.AXIS_X, MotionEvent.AXIS_Y);final boolean z = has(e, MotionEvent.AXIS_Z) && has(e, MotionEvent.AXIS_RZ) || !has(e, MotionEvent.AXIS_RX);stick(2, e, z ? MotionEvent.AXIS_Z : MotionEvent.AXIS_RX, z ? MotionEvent.AXIS_RZ : MotionEvent.AXIS_RY);
        a[4] = Math.max(axis(e, MotionEvent.AXIS_LTRIGGER), axis(e, MotionEvent.AXIS_BRAKE));a[5] = Math.max(axis(e, MotionEvent.AXIS_RTRIGGER), axis(e, MotionEvent.AXIS_GAS));
        final float hx = e.getAxisValue(MotionEvent.AXIS_HAT_X), hy = e.getAxisValue(MotionEvent.AXIS_HAT_Y);hat = (hy < -.5f ? 1 << 12 : 0) | (hy > .5f ? 1 << 13 : 0) | (hx < -.5f ? 1 << 14 : 0) | (hx > .5f ? 1 << 15 : 0);send();return true;
    }
}
