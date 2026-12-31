// 手柄。原版程序每拍问一次按着什么、杆推到哪，答的是键盘、手柄、走查脚本三路合起来的。只有一位玩家、一种样式：掌机（触屏只有掌机才收）。
// 两次问之间按下又松开的也记着，下一次照样答一回，短按不会丢。震动、体感、别的样式都答没有，原程序就不再往下问。
#include "hle.h"
#include "dm_input.h"
#include <math.h>
#include <stdatomic.h>
void lb_filter(uint64_t *buttons, int32_t *stick);          // ui/logbook/bridge.c：翻开着整页时按键归它
_Atomic unsigned dm_ls_accept;                              // 原程序收到过几下确认（towns/navigation/kit.inc：底栏按下的样子）
enum { KEYS, PAD, SCRIPT, FROM };
static struct { _Atomic uint64_t down, hit, stick; } in[FROM];      // hit：按下以后还没答过的；stick：四根轴各 16 位
static _Atomic int away;
static void put(int k, uint64_t b, int32_t lx, int32_t ly, int32_t rx, int32_t ry) {
    #define AXIS(v, i) ((uint64_t)(uint16_t)((v) > DM_STICK_MAX ? DM_STICK_MAX : (v) < -DM_STICK_MAX ? -DM_STICK_MAX : (v)) << 16 * (i))
    atomic_store(&in[k].stick, AXIS(lx, 0) | AXIS(ly, 1) | AXIS(rx, 2) | AXIS(ry, 3));
    const uint64_t was = atomic_exchange(&in[k].down, b); atomic_fetch_or(&in[k].hit, b & ~was);
}
void dm_input_set(uint64_t b, int32_t lx, int32_t ly, int32_t rx, int32_t ry) { put(KEYS, b, lx, ly, rx, ry); }
void dm_pad_set(uint64_t b, int32_t lx, int32_t ly, int32_t rx, int32_t ry) { put(PAD, b, lx, ly, rx, ry); }
void dm_script_set(uint64_t b) { put(SCRIPT, b, 0, 0, 0, 0); }
void dm_press(uint64_t b) { atomic_fetch_or(&in[SCRIPT].hit, b); }
void dm_input_hold(int on) { if (!on) for (int k = 0; k < FROM; k++) atomic_store(&in[k].hit, 0); atomic_store(&away, on); }

typedef struct { int64_t nth; uint64_t buttons; int32_t stick[4]; uint32_t attr, _0; } Npad;
_Static_assert(sizeof(Npad) == 0x28, "nn::hid::NpadHandheldState");
enum { HANDHELD_ID = 0x20, HANDHELD_STYLE = 2, ALL_CONNECTED = 0x3f };      // 主机、左右两半都接着，都是有线的
HLE_FORCE("_ZN2nn3hid12GetNpadStateEPNS0_17NpadHandheldStateERKj", "手柄：三路输入合起来", void, h_pad, Npad *o, const uint32_t *id) {
    static int64_t nth; static uint64_t was; (void)id;
    *o = (Npad){.nth = ++nth, .attr = ALL_CONNECTED};
    if (!atomic_load(&away)) {
        for (int k = 0; k < FROM; k++) o->buttons |= atomic_load(&in[k].down) | atomic_exchange(&in[k].hit, 0);
        const uint64_t keys = atomic_load(&in[KEYS].stick), pad = atomic_load(&in[PAD].stick);
        for (int i = 0; i < 2; i++) {
            const uint32_t v = (uint32_t)(keys >> 32 * i) ?: (uint32_t)(pad >> 32 * i); int32_t x = (int16_t)v, y = (int16_t)(v >> 16);      // 键盘在推就听键盘的
            const float far = hypotf(x, y); if (far > DM_STICK_MAX) { x = x * (DM_STICK_MAX / far); y = y * (DM_STICK_MAX / far); }                      // 真摇杆推不出圆圈
            const int half = DM_STICK_MAX / 2; o->stick[2 * i] = x; o->stick[2 * i + 1] = y;
            o->buttons |= (uint64_t)((x < -half) | (y > half) << 1 | (x > half) << 2 | (y < -half) << 3) << (16 + 4 * i);                                   // 推过一半，另算按了左、上、右、下
        }
    }
    lb_filter(&o->buttons, o->stick);
    if (o->buttons & ~was & DM_BTN_A) atomic_fetch_add(&dm_ls_accept, 1);
    was = o->buttons;
}
HLE_FORCE("_ZN2nn3hid15GetNpadStyleSetERKj", "手柄：只有掌机", uint32_t, h_pad_style, const uint32_t *id) { return *id == HANDHELD_ID ? HANDHELD_STYLE : 0; }
static long grip;
HLE_FORCE("_ZN2nn3hid18SetNpadJoyHoldTypeENS0_15NpadJoyHoldTypeE", "手柄：横拿竖拿", void, h_pad_grip_set, long g) { grip = g; }
HLE_FORCE("_ZN2nn3hid18GetNpadJoyHoldTypeEv", "手柄：横拿竖拿", long, h_pad_grip, void) { return grip; }
// 找不到手柄才弹的说明。永远接着一只，弹不到；真叫到就答选好了
HLE_FORCE("_ZN2nn3hid21ShowControllerSupportEPNS0_27ControllerSupportResultInfoERKNS0_20ControllerSupportArgE", "手柄说明：接着一只", Result, h_pad_help, int32_t *o, const void *arg) {
    (void)arg; o[0] = 1; o[1] = HANDHELD_ID; return RES_OK;
}
// 用不着的：准备、登记，别的样式，震动，体感
#define NONE(name, why, ret, cname) HLE_FORCE(name, why, ret, cname, void) { return (ret)0; }
#define BLANK(name, cname) HLE_FORCE(name, "手柄：没有这种样式", void, cname, Npad *o) { memset(o, 0, sizeof *o); }
NONE("_ZN2nn3hid14InitializeNpadEv", "手柄：用不着准备", int, h_pad_init)
NONE("_ZN2nn3hid22SetSupportedNpadIdTypeEPKjm", "手柄：只有一位玩家", int, h_pad_ids)
NONE("_ZN2nn3hid24SetSupportedNpadStyleSetENS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE", "手柄：只有掌机", int, h_pad_styles)
NONE("_ZN2nn3hid29SetNpadHandheldActivationModeENS0_26NpadHandheldActivationModeE", "手柄：一直接着", int, h_pad_mode)
BLANK("_ZN2nn3hid12GetNpadStateEPNS0_16NpadFullKeyStateERKj", h_pad_full)
BLANK("_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyDualStateERKj", h_pad_dual)
BLANK("_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyLeftStateERKj", h_pad_left)
BLANK("_ZN2nn3hid12GetNpadStateEPNS0_17NpadJoyRightStateERKj", h_pad_right)
NONE("_ZN2nn3hid25GetVibrationDeviceHandlesEPNS0_21VibrationDeviceHandleEiRKjNS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE", "震动：没有", int, h_shake_list)
NONE("_ZN2nn3hid25InitializeVibrationDeviceERKNS0_21VibrationDeviceHandleE", "震动：没有", int, h_shake_init)
NONE("_ZN2nn3hid22GetVibrationDeviceInfoEPNS0_19VibrationDeviceInfoERKNS0_21VibrationDeviceHandleE", "震动：没有", int, h_shake_info)
NONE("_ZN2nn3hid18SendVibrationValueERKNS0_21VibrationDeviceHandleERKNS0_14VibrationValueE", "震动：没有", int, h_shake)
NONE("_ZN2nn3hid6detail19SendVibrationValuesEPKNS0_21VibrationDeviceHandleEPKNS0_14VibrationValueEi", "震动：没有", int, h_shakes)
NONE("_ZN2nn3hid23GetSixAxisSensorHandlesEPNS0_19SixAxisSensorHandleEiRKjNS_4util10BitFlagSetILi32ENS0_12NpadStyleTagEEE", "体感：没有", int, h_tilt_list)
NONE("_ZN2nn3hid18StartSixAxisSensorERKNS0_19SixAxisSensorHandleE", "体感：没有", int, h_tilt_start)
NONE("_ZN2nn3hid21GetSixAxisSensorStateEPNS0_18SixAxisSensorStateERKNS0_19SixAxisSensorHandleE", "体感：没有", int, h_tilt)
