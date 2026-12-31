// 键盘上哪个键当哪个钮。
#ifndef INPUT_MAP_H
#define INPUT_MAP_H

#include "dm_input.h"

#include <stdint.h>
#include <string.h>

#define KEY_MAP_CODES 128

// 键位表里的值，也是 held 里的位号。四个方向在三组里次序相同，所以换组只要加减。
enum {
    KEY_FN_NONE = -1,
    KEY_FN_A, KEY_FN_B, KEY_FN_X, KEY_FN_Y, KEY_FN_LS, KEY_FN_RS, KEY_FN_L, KEY_FN_R,
    KEY_FN_ZL, KEY_FN_ZR, KEY_FN_PLUS, KEY_FN_MINUS,
    KEY_FN_LEFT, KEY_FN_UP, KEY_FN_RIGHT, KEY_FN_DOWN,
    KEY_FN_LSTICK_LEFT, KEY_FN_LSTICK_UP, KEY_FN_LSTICK_RIGHT, KEY_FN_LSTICK_DOWN,
    KEY_FN_RSTICK_LEFT, KEY_FN_RSTICK_UP, KEY_FN_RSTICK_RIGHT, KEY_FN_RSTICK_DOWN,
    KEY_FN_COUNT
};

// key_state_buttons 直接截 held 的低 16 位，靠的就是这个次序
_Static_assert(DM_BTN_A == 1u << KEY_FN_A && DM_BTN_LS == 1u << KEY_FN_LS && DM_BTN_ZL == 1u << KEY_FN_ZL &&
               DM_BTN_PLUS == 1u << KEY_FN_PLUS && DM_BTN_LEFT == 1u << KEY_FN_LEFT &&
               DM_BTN_DOWN == 1u << KEY_FN_DOWN, "DM_BTN_* 的位变了");

typedef struct { int8_t fn[KEY_MAP_CODES]; } key_map;

typedef struct {
    uint32_t held;
    // 每个键按下那一刻当的是什么（值加 1，0 是没按）。松开时认这个，Shift 和键位表中途变了也不会卡键
    uint8_t as[KEY_MAP_CODES];
} key_state;

static inline void key_map_default(key_map *m) {
    memset(m->fn, KEY_FN_NONE, sizeof m->fn);
    m->fn[38] = KEY_FN_A;             // J
    m->fn[40] = KEY_FN_B;             // K
    m->fn[32] = KEY_FN_X;             // U
    m->fn[34] = KEY_FN_Y;             // I
    m->fn[3] = KEY_FN_LS;             // F
    m->fn[5] = KEY_FN_RS;             // G
    m->fn[12] = KEY_FN_L;             // Q
    m->fn[14] = KEY_FN_R;             // E
    m->fn[6] = KEY_FN_ZL;             // Z
    m->fn[8] = KEY_FN_ZR;             // C
    m->fn[13] = KEY_FN_LSTICK_UP;     // W
    m->fn[1] = KEY_FN_LSTICK_DOWN;    // S
    m->fn[0] = KEY_FN_LSTICK_LEFT;    // A
    m->fn[2] = KEY_FN_LSTICK_RIGHT;   // D
    m->fn[123] = KEY_FN_LEFT;
    m->fn[126] = KEY_FN_UP;
    m->fn[124] = KEY_FN_RIGHT;
    m->fn[125] = KEY_FN_DOWN;
}

static inline void key_state_clear(key_state *s) { memset(s, 0, sizeof *s); }

static inline int key_state_event(key_state *s, const key_map *m, unsigned code, int down, int shift) {
    if (code >= KEY_MAP_CODES || !down == !s->as[code]) return 0;
    if (down) {
        int fn = m->fn[code];
        if (fn < 0 || fn >= KEY_FN_COUNT) return 0;
        // 只管键盘上那四个方向键，而且它们还当方向钮；改绑成别的就照改的来
        if (shift && code >= 123 && code <= 126 && fn >= KEY_FN_LEFT && fn <= KEY_FN_DOWN)
            fn += KEY_FN_RSTICK_LEFT - KEY_FN_LEFT;
        s->as[code] = (uint8_t)(fn + 1);
    } else {
        s->as[code] = 0;
    }
    // 从头合一遍：几个键当同一个钮时，还有一个按着就仍算按着
    s->held = 0;
    for (int i = 0; i < KEY_MAP_CODES; i++)
        if (s->as[i]) s->held |= 1u << (s->as[i] - 1);
    return 1;
}

static inline uint64_t key_state_buttons(uint32_t held) { return held & 0xffffu; }

static inline int32_t key_axis(uint32_t held, int plus, int minus) {
    return ((int32_t)(held >> plus & 1) - (int32_t)(held >> minus & 1)) * DM_STICK_MAX;
}

static inline void key_state_sticks(uint32_t held, int32_t *lx, int32_t *ly, int32_t *rx, int32_t *ry) {
    *lx = key_axis(held, KEY_FN_LSTICK_RIGHT, KEY_FN_LSTICK_LEFT);
    *ly = key_axis(held, KEY_FN_LSTICK_UP, KEY_FN_LSTICK_DOWN);
    *rx = key_axis(held, KEY_FN_RSTICK_RIGHT, KEY_FN_RSTICK_LEFT);
    *ry = key_axis(held, KEY_FN_RSTICK_UP, KEY_FN_RSTICK_DOWN);
}

#endif
