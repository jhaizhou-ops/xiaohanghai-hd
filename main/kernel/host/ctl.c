// 走查脚本：测试程序往 DM_CTL 指的文本文件里添行，这里照着按键、点画面、截图。
#include "hle.h"
#include "dm_input.h"
#include "front.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#define MS 1000000ull
#define LINE_BYTES 1200
#define POLL_NS (30 * MS)
#define GAP_NS (40 * MS)
#define DRAG_STEP_NS (6 * MS)      // 睡觉总会多睡一点，要 5–10 毫秒就按 6 毫秒排
#define DEFAULT_HOLD 0.15
#define NUMBER_MAX 1e9             // 再大，换成纳秒就要溢出

static const struct { const char *name; uint64_t bit; } BUTTONS[] = {
    {"A", DM_BTN_A},       {"B", DM_BTN_B},         {"X", DM_BTN_X},       {"Y", DM_BTN_Y},
    {"LS", DM_BTN_LS},     {"RS", DM_BTN_RS},       {"L", DM_BTN_L},       {"R", DM_BTN_R},
    {"ZL", DM_BTN_ZL},     {"ZR", DM_BTN_ZR},       {"Plus", DM_BTN_PLUS}, {"Minus", DM_BTN_MINUS},
    {"Left", DM_BTN_LEFT}, {"Up", DM_BTN_UP},       {"Right", DM_BTN_RIGHT}, {"Down", DM_BTN_DOWN},
};

static void sleep_until(uint64_t t) {
    for (uint64_t now; (now = now_ns()) < t;) {
        uint64_t left = t - now;
        struct timespec ts = {(time_t)(left / 1000000000u), (long)(left % 1000000000u)};
        nanosleep(&ts, NULL);
    }
}

static uint64_t to_ns(double sec) { return (uint64_t)(sec * 1e9 + 0.5); }

// 不用 strtod：它把 T0x0.5 里的 0x0.5 当成十六进制，小数点还跟着系统语言变。
static int number(const char **p, double *out) {
    const char *s = *p;
    double v = 0, scale = 1;
    int digits = 0;
    for (; *s >= '0' && *s <= '9'; s++, digits++) v = v * 10 + (*s - '0');
    if (*s == '.')
        // 十五位以后不影响结果，再乘下去会溢出
        for (s++; *s >= '0' && *s <= '9'; s++, digits++)
            if (scale < 1e15) v = v * 10 + (*s - '0'), scale *= 10;
    if (!digits || !(v / scale <= NUMBER_MAX)) return 0;
    *out = v / scale;
    *p = s;
    return 1;
}

static int fraction(const char **p, float *out) {
    double v;
    if (!number(p, &v) || v > 1) return 0;
    *out = (float)v;
    return 1;
}

static void bad(const char *word, size_t n, const char *line) {
    LOG("[RED] DM_CTL: 不认得「%.*s」，这行没做：%s", (int)n, word, line);
}

static void touch_at(float x, float y) {
    dm_touch t = {.id = 0, .x = x, .y = y};
    dm_touch_set(&t, 1);
}

static uint64_t button(const char *name, size_t n) {
    for (size_t i = 0; i < sizeof BUTTONS / sizeof *BUTTONS; i++)
        if (strlen(BUTTONS[i].name) == n && !strncasecmp(BUTTONS[i].name, name, n)) return BUTTONS[i].bit;
    return 0;
}

// 按键和点画面：什么[~秒]
static void do_press(const char *line) {
    size_t what = strcspn(line, "~");
    double sec = DEFAULT_HOLD;
    if (line[what]) {
        const char *p = line + what + 1;
        if (!number(&p, &sec) || *p) { bad(line + what, strlen(line + what), line); return; }
    }

    int touch = line[0] == 'T';   // 没有一个钮的名字是 T 打头
    uint64_t buttons = 0;
    float x = 0, y = 0;
    if (touch) {
        const char *p = line + 1;
        if (!fraction(&p, &x) || *p++ != 'x' || !fraction(&p, &y) || p != line + what) {
            bad(line, what, line);
            return;
        }
    } else {
        for (const char *p = line;; p++) {
            size_t n = strcspn(p, "+~");
            uint64_t bit = button(p, n);
            if (!bit) { bad(p, n, line); return; }
            buttons |= bit;
            p += n;
            if (*p != '+') break;
        }
    }

    LOG("DM_CTL: press %.*s %.3f 秒", (int)what, line, sec);
    uint64_t end = now_ns() + to_ns(sec);
    if (touch) touch_at(x, y); else dm_script_set(buttons);
    sleep_until(end);
    if (touch) dm_touch_set(NULL, 0); else dm_script_set(0);
    sleep_until(now_ns() + GAP_NS);   // 不松一会儿，连着两个 A 会被当成一次长按
}

static void do_drag(const char *line) {
    const char *p = line + 4;
    float at[4];
    double sec = 0;
    for (int i = 0; i < 5; i++) {
        p += strspn(p, " \t");
        const char *word = p;
        int ok = i < 4 ? fraction(&p, &at[i]) : number(&p, &sec);
        if (!ok || (i < 4 ? *p != ' ' && *p != '\t' : *p != 0)) {
            bad(word, i < 4 ? strcspn(word, " \t") : strlen(word), line);
            return;
        }
    }

    LOG("DM_CTL: drag %s", line + 5);
    uint64_t start = now_ns(), total = to_ns(sec), now;
    touch_at(at[0], at[1]);
    while ((now = now_ns()) < start + total) {
        uint64_t left = start + total - now, step = DRAG_STEP_NS;
        // 快到头时把剩下的匀开，免得最后一步太碎
        if (left <= 10 * MS) step = left;
        else if (left < 2 * DRAG_STEP_NS) step = left / 2;
        sleep_until(now + step);
        now = now_ns();
        if (now >= start + total) break;
        float f = (float)((double)(now - start) / (double)total);
        touch_at(at[0] + (at[2] - at[0]) * f, at[1] + (at[3] - at[1]) * f);
    }
    touch_at(at[2], at[3]);
    dm_touch_set(NULL, 0);
}

static void do_shot(const char *line) {
    // 图是下一格才存的，那时 line 早换了内容；所以给一份不回收的，只在测试时用，漏这点不要紧
    char *path = line[5] ? strdup(line + 5) : NULL;
    if (!path) { bad(line, strlen(line), line); return; }
    LOG("DM_CTL: shot %s", path);
    dm_gfx_shot_at(1, path);
}

static void do_env(char *line) {
    char *name = line + 4, *eq = strchr(name, '=');
    if (!eq || eq == name) { bad(name, strlen(name), line); return; }
    LOG("DM_CTL: env %s", name);
    *eq = 0;
    if (setenv(name, eq + 1, 1)) LOG("[RED] DM_CTL: 环境变量 %s 没改成", name);
}

static void do_line(char *line) {
    if (!strncmp(line, "drag ", 5)) do_drag(line);
    else if (!strncmp(line, "shot ", 5)) do_shot(line);
    else if (!strncmp(line, "env ", 4)) do_env(line);
    else if (!strcmp(line, "dump")) crash_dump_now("DM_CTL dump");
    else do_press(line);
}

// 从第 *done 个字节起取一整行，没有写完整的行还 0。每回重开，因为测试那头可能把整个文件换掉。
static int next_line(const char *path, long *done, char *line, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int c = EOF;
    size_t n = 0;
    if (!fseek(f, *done, SEEK_SET))
        while ((c = getc(f)) != EOF && c != '\n') {
            if (n <= LINE_BYTES) line[n] = (char)c;   // 多留一格给行尾的 \r
            n++;
        }
    fclose(f);
    if (c != '\n') return 0;
    *done += (long)n + 1;
    if (n && n <= LINE_BYTES + 1 && line[n - 1] == '\r') n--;
    line[n <= LINE_BYTES ? n : LINE_BYTES] = 0;
    *len = n;
    return 1;
}

static void *ctl_main(void *arg) {
    const char *path = arg;
    char line[LINE_BYTES + 1];
    long done = 0;
    size_t len;
    for (;;) {
        if (!next_line(path, &done, line, &len)) sleep_until(now_ns() + POLL_NS);
        else if (len > LINE_BYTES) LOG("[RED] DM_CTL: 一行有 %zu 字节，超过 %d，没做：%.40s…", len, LINE_BYTES, line);
        else if (len) do_line(line);
    }
    return NULL;
}

void hid_keys_init(void) {
    const char *env = getenv("DM_CTL");
    if (!env || !*env) return;
    char *path = strdup(env);   // 脚本自己会改环境变量，原来那块不能一直拿着
    pthread_t t;
    if (!path || pthread_create(&t, NULL, ctl_main, path)) {
        LOG("[RED] DM_CTL: 开不了线程，脚本不会做");
        free(path);
        return;
    }
    pthread_detach(t);
}
