#include <stdio.h>
#include <string.h>
#include "pfl.h"
#include "app.h"

typedef struct { int target, idx; char label[40]; } Tgt;
static Tgt s_t[8];
static int s_nt, s_ts;

static void targets(App *a)
{
    Project *p = &a->proj;
    Channel *c = &p->ch[a->sel];
    int mt = c->mixTrack;
    const char *mn = mt ? p->mix[mt].name : "Master";
    s_nt = 0;
#define T(tg, ix, ...) do { s_t[s_nt].target = tg, s_t[s_nt].idx = ix; snprintf(s_t[s_nt].label, sizeof(s_t[0].label), __VA_ARGS__); s_nt++; } while (0)
    T(AT_CH_VOL, a->sel, "%s - volume", c->name);
    T(AT_CH_PAN, a->sel, "%s - pan", c->name);
    if (c->type == CH_SYNTH || c->type == CH_ROMPLER || c->type == CH_DRAW) T(AT_CH_CUT, a->sel, "%s - filter cutoff", c->name);
    T(AT_MIX_VOL, mt, "Mixer %s - volume", mn);
    T(AT_MIX_PAN, mt, "Mixer %s - pan", mn);
    T(AT_MIX_DLY, mt, "Mixer %s - delay send", mn);
    T(AT_MIX_REV, mt, "Mixer %s - reverb send", mn);
#undef T
}

#define AT_X 120
#define AT_Y (TB_H + 30)
#define AT_W 240
#define AT_RH 15

void autotgt_open(App *a)
{
    targets(a);
    s_ts = 0;
    a->overlay = OV_AUTOTGT;
}

void autotgt_draw(App *a, Surf *s)
{
    char t[48];
    snprintf(t, sizeof(t), "Automate - %s", a->proj.ch[a->sel].name);
    int h = TITLE_H + 10 + s_nt * AT_RH + 18;
    ui_dialog(s, AT_X, AT_Y, AT_W, h, t);
    int y = AT_Y + TITLE_H + 5;
    for (int i = 0; i < s_nt; i++, y += AT_RH) {
        if (i == s_ts) gfx_fill(s, AT_X + 3, y, AT_W - 6, AT_RH - 1, HEXC(0x4A555C));
        ui_text_box(s, F_SMALL, AT_X + 10, y, AT_W - 20, AT_RH - 1, ui_fit(F_SMALL, s_t[i].label, AT_W - 20), i == s_ts ? HEXC(0xFFC27A) : C_TEXT, AL_L);
    }
    ui_text_box(s, F_SMALL, AT_X + 10, y + 2, AT_W - 20, 13, "Pick a channel in the rack to automate it", HEXC(0x9AA6AD), AL_L);
}

static int s_edit = -1, s_pt;

void auto_edit(App *a, int i)
{
    s_edit = i;
    s_pt = 0;
    a->overlay = OV_AUTO;
}

void autotgt_input(App *a, In *in)
{
    if (in->rep & BT_UP) s_ts = (s_ts + s_nt - 1) % s_nt;
    if (in->rep & BT_DOWN) s_ts = (s_ts + 1) % s_nt;
    if (in->down & BT_CIR) { a->overlay = OV_NONE; return; }
    if (!(in->down & BT_CRO)) return;
    Project *p = &a->proj;

    int bars = 0;
    while (bars < 4 && a->plBar + bars < DSFL_PL_BARS && engine_clip_at(p, a->plTrack, a->plBar + bars) < 0 &&
           engine_auto_at(p, a->plTrack, a->plBar + bars) < 0)
        bars++;
    a->overlay = OV_NONE;
    if (!bars) {
        app_status(a, "That spot is taken - move to an empty bar first");
        return;
    }
    hist_push(a);
    app_lock();
    int k = engine_auto_add(p, a->plTrack, a->plBar, s_t[s_ts].target, s_t[s_ts].idx, bars);
    app_unlock();
    if (k < 0) {
        app_status(a, "All 16 automation clips are in use");
        return;
    }
    auto_edit(a, k);
}

#define AE_X 8
#define AE_Y (TB_H + 6)
#define AE_W (GW - 16)
#define AE_H 226
#define CV_X (AE_X + 10)
#define CV_Y (AE_Y + TITLE_H + 26)
#define CV_W (AE_W - 20)
#define CV_H 132

#define CV_IN 5
static int px_x(int x) { return CV_X + CV_IN + x * (CV_W - 1 - 2 * CV_IN) / 255; }
static int px_y(int y) { return CV_Y + CV_H - 1 - CV_IN - y * (CV_H - 1 - 2 * CV_IN) / 255; }

static void value_text(const Project *p, const AutoClip *c, int y, char *b, int n)
{
    int v;
    switch (c->target) {
    case AT_CH_PAN: case AT_MIX_PAN:
        v = -64 + (y * 127 + 127) / 255;
        if (v == 0) snprintf(b, n, "C");
        else snprintf(b, n, "%c%d", v < 0 ? 'L' : 'R', v < 0 ? -v : v);
        break;
    case AT_CH_CUT: snprintf(b, n, "%d", (y * 127 + 127) / 255); break;
    default: snprintf(b, n, "%d%%", ((y * 127 + 127) / 255) * 100 / 127); break;
    }
    (void)p;
}

void auto_draw(App *a, Surf *s)
{
    Project *p = &a->proj;
    if (s_edit < 0 || !p->autos[s_edit].used) return;
    AutoClip *c = &p->autos[s_edit];
    char t[64], nm[48];
    engine_auto_name(p, c, nm, sizeof(nm));
    snprintf(t, sizeof(t), "Automation - %s", nm);
    ui_dialog(s, AE_X, AE_Y, AE_W, AE_H, t);
    char info[64];
    snprintf(info, sizeof(info), "bars %d-%d on track %d", c->bar + 1, c->bar + c->len, c->track + 1);
    ui_text_box(s, F_SMALL, AE_X + 10, AE_Y + TITLE_H + 5, 200, 14, info, HEXC(0xAEB9C0), AL_L);

    gfx_fill(s, CV_X, CV_Y, CV_W, CV_H, C_LCD);
    int beats = c->len * 4;
    for (int b = 1; b < beats; b++) {
        int x = CV_X + b * (CV_W - 1) / beats;
        gfx_vline(s, x, CV_Y, CV_H, b % 4 ? HEXC(0x252D31) : HEXC(0x3A464C));
    }
    for (int q = 1; q < 4; q++) gfx_hline(s, CV_X, CV_Y + q * CV_H / 4, CV_W, HEXC(0x252D31));
    gfx_rect(s, CV_X, CV_Y, CV_W, CV_H, C_LINE);
    audit_border(CV_X, CV_Y, CV_W, CV_H, 0, "automation curve");

    int prevY = -1, xa = px_x(0), xb = px_x(255);
    for (int x = xa; x <= xb; x++) {
        int y = px_y(engine_auto_y(c, (x - xa) * 255 / (xb - xa)));
        gfx_blend(s, x, y, 1, CV_Y + CV_H - 1 - y, C_ACCENT, 3);
        if (prevY >= 0) {
            int y0 = prevY < y ? prevY : y, y1 = prevY < y ? y : prevY;
            gfx_vline(s, x, y0, y1 - y0 + 1, C_ACCENT);
        } else gfx_pixel_blend(s, x, y, C_ACCENT, 16);
        prevY = y;
    }
    for (int i = 0; i < c->n; i++) {
        int x = px_x(c->pt[i].x), y = px_y(c->pt[i].y), cur = i == s_pt;
        gfx_fill(s, x - 2, y - 2, 5, 5, cur ? HEXC(0xFFFFFF) : C_ACCENT);
        gfx_rect(s, x - 3, y - 3, 7, 7, cur ? C_ACCENT : HEXC(0x1B2124));
    }

    int ry = CV_Y + CV_H + 6;
    char v[16], b[64];
    value_text(p, c, c->pt[s_pt].y, v, sizeof(v));
    snprintf(b, sizeof(b), "point %d/%d   value %s", s_pt + 1, c->n, v);
    ui_lcd(s, AE_X + 10, ry, 220, 16, b, C_LCD_TXT);
    ui_text_box(s, F_SMALL, AE_X + 240, ry, AE_W - 250, 16, "Plays while the song (SONG) plays", HEXC(0x9AA6AD), AL_R);
}

static void clampi_pt(AutoClip *c, int i)
{
    int lo = i == 0 ? 0 : c->pt[i - 1].x, hi = i == c->n - 1 ? 255 : c->pt[i + 1].x;
    if (i == 0) c->pt[i].x = 0;
    else if (i == c->n - 1) c->pt[i].x = 255;
    else if (c->pt[i].x < lo) c->pt[i].x = (uint8_t)lo;
    else if (c->pt[i].x > hi) c->pt[i].x = (uint8_t)hi;
}

void auto_input(App *a, In *in)
{
    Project *p = &a->proj;
    if (s_edit < 0 || !p->autos[s_edit].used) { a->overlay = OV_NONE; return; }
    AutoClip *c = &p->autos[s_edit];
    if (in->down & BT_CIR) { a->overlay = OV_NONE; return; }
    if ((in->rep & BT_LEFT) && !in->L && !in->R) s_pt = (s_pt + c->n - 1) % c->n;
    if ((in->rep & BT_RIGHT) && !in->L && !in->R) s_pt = (s_pt + 1) % c->n;
    int dy = 0, dx = 0;
    if (in->ay) dy = -in->ay / 24;
    if (in->ax) dx = in->ax / 32;
    if (in->rep & BT_UP) dy += in->L || in->R ? 1 : 8;
    if (in->rep & BT_DOWN) dy -= in->L || in->R ? 1 : 8;
    if (dx || dy) {
        static int lastFrame;
        if (lastFrame != a->frame - 1 || !(in->ax || in->ay)) hist_push(a);
        lastFrame = a->frame;
        app_lock();
        int y = c->pt[s_pt].y + dy, x = c->pt[s_pt].x + dx;
        c->pt[s_pt].y = (uint8_t)(y < 0 ? 0 : y > 255 ? 255 : y);
        c->pt[s_pt].x = (uint8_t)(x < 0 ? 0 : x > 255 ? 255 : x);
        clampi_pt(c, s_pt);
        app_unlock();
    }
    if ((in->down & BT_CRO) && c->n < AUTO_PTS) {
        hist_push(a);
        app_lock();
        int i = s_pt < c->n - 1 ? s_pt : s_pt - 1;
        memmove(&c->pt[i + 2], &c->pt[i + 1], (size_t)(c->n - i - 1) * sizeof(c->pt[0]));
        c->pt[i + 1].x = (uint8_t)((c->pt[i].x + c->pt[i + 2].x) / 2);
        c->pt[i + 1].y = (uint8_t)engine_auto_y(c, c->pt[i + 1].x);
        c->n++;
        app_unlock();
        s_pt = i + 1;
    }
    if ((in->down & BT_SQU) && s_pt > 0 && s_pt < c->n - 1) {
        hist_push(a);
        app_lock();
        memmove(&c->pt[s_pt], &c->pt[s_pt + 1], (size_t)(c->n - s_pt - 1) * sizeof(c->pt[0]));
        c->n--;
        app_unlock();
        if (s_pt >= c->n) s_pt = c->n - 1;
    }
}
