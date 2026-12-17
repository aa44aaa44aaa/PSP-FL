#include <stdio.h>
#include <string.h>
#include "pfl.h"
#include "app.h"
#include "audio_ds.h"
#include "syrum_host.h"
#include "../syrum/synth.h"

static const struct {
    const char *name;
    int n;
    int8_t ids[14];
} k_pages[] = {
    { "OSC A", 12, { P_A_ON, P_A_TBL, P_A_WT, P_A_UNI, P_A_DET, P_A_BLEND, P_A_OCT, P_A_SEMI, P_A_FINE, P_A_PAN, P_A_LVL, P_A_PHASE } },
    { "OSC B", 12, { P_B_ON, P_B_TBL, P_B_WT, P_B_UNI, P_B_DET, P_B_BLEND, P_B_OCT, P_B_SEMI, P_B_FINE, P_B_PAN, P_B_LVL, P_B_PHASE } },
    { "FILTER + AMP", 13,
        { P_F_ON, P_F_TYPE, P_F_CUT, P_F_RES, P_F_DRIVE, P_F_FAT, P_F_MIX, P_F_KEY, P_E1_A, P_E1_H, P_E1_D, P_E1_S, P_E1_R } },
    { "ENV 2 + LFO 1", 10, { P_E2_A, P_E2_D, P_E2_S, P_E2_R, P_E2_AMT, P_L1_SHAPE, P_L1_RATE, P_L1_DEPTH, P_L1_DEST, P_L1_RISE } },
    { "LFO 2 + DIST", 9, { P_L2_SHAPE, P_L2_RATE, P_L2_DEPTH, P_L2_DEST, P_L2_RISE, P_D_MODE, P_D_DRIVE, P_D_TONE, P_D_MIX } },
    { "FX + VOICE", 13,
        { P_DL_TIME, P_DL_FDBK, P_DL_TONE, P_DL_MIX, P_RV_SIZE, P_RV_DAMP, P_RV_WIDTH, P_RV_MIX, P_POLY, P_GLIDE, P_VELO, P_MASTER,
            P_LEGATO } },
};
#define NPAGES (int)(sizeof(k_pages) / sizeof(k_pages[0]))
#define COLS 7
#define SW_X 6
#define SW_Y 27
#define SW_W (GW - 12)
#define SW_H 222
#define SY (SW_Y + TITLE_H + 1)

static void close_ed(App *a)
{
    memcpy(a->proj.syrum, syrum_patch(), sizeof(SyrPatch));
    syrum_host_edit(0);
    a->overlay = OV_CHAN;
    a->dirty = 1;
}

static int build(App *a, Cell *c)
{
    SyrPatch *sp = syrum_patch();
    int n = k_pages[a->syPage].n, w = (SW_W - 16) / COLS;
    for (int i = 0; i < n; i++) {
        int id = k_pages[a->syPage].ids[i];
        const SyrParamInfo *pi = &g_syrParams[id];
        Cell *k = &c[i];
        memset(k, 0, sizeof(*k));
        k->kind = CK_KNOB;
        k->id = id;
        k->label = pi->label;
        k->x = (int16_t)(SW_X + 8 + (i % COLS) * w), k->y = (int16_t)(SY + 100 + (i / COLS) * 50), k->w = (int16_t)w, k->h = 41;
        k->v = sp->p[id], k->mn = pi->min, k->mx = pi->max, k->bip = pi->min < 0;
        syrum_param_format(id, sp->p[id], k->val, sizeof(k->val));
    }
    return n;
}

void syr_draw(App *a, Surf *s)
{
    if (!syrum_host_ready()) {
        ui_dialog(s, 120, 90, 240, 80, "Syrum");
        ui_text_c(s, F_SMALL, 120, 240, 124, "Syrum isn't running", C_TEXT);
        return;
    }
    syrum_host_edit(1);
    SyrPatch *sp = syrum_patch();
    char t[48];
    snprintf(t, sizeof(t), "Syrum - %s", sp->name);
    ui_dialog(s, SW_X, SW_Y, SW_W, SW_H, t);
    int tx = SW_X + 8;
    for (int i = 0; i < NPAGES; i++) {
        int w = ui_tw(F_SMALL, k_pages[i].name) + 12;
        ui_btn(s, tx, SY + 5, w, 15, k_pages[i].name, i == a->syPage, 0);
        tx += w + 4;
    }
    int osc = a->syPage == 1 ? 1 : 0;
    int dy = SY + 26, dw = 250;
    gfx_fill(s, SW_X + 8, dy, dw, 58, C_LCD);
    gfx_fill(s, SW_X + 8, dy, dw, 13, HEXC(0x252D31));
    snprintf(t, sizeof(t), "OSC %c  %s", 'A' + osc, syrum_table_name(sp->p[osc ? P_B_TBL : P_A_TBL]));
    ui_text_box(s, F_SMALL, SW_X + 12, dy, dw - 8, 13, t, HEXC(0x4FD6E0), AL_L);
    int my = dy + 13 + 22;
    gfx_hline(s, SW_X + 8, my, dw, HEXC(0x2A3438));
    static int16_t wv[260];
    syrum_morph_view(osc, wv, dw - 4);
    for (int i = 1; i < dw - 4; i++)
        gfx_line(s, SW_X + 10 + i - 1, my - wv[i - 1] * 19 / 32768, SW_X + 10 + i, my - wv[i] * 19 / 32768, HEXC(0x4FD6E0));
    int ix = SW_X + 8 + dw + 6, iw = SW_X + SW_W - 8 - ix;
    gfx_fill(s, ix, dy, iw, 58, C_LCD);
    int st, e1 = syrum_env_view(0, &st), cut = syrum_cutoff_view();
    snprintf(t, sizeof(t), "%d", syrum_voices());
    ui_text_box(s, F_SMALL, ix + 6, dy + 3, 60, 12, "VOICES", HEXC(0xAEB9C0), AL_L);
    ui_text_box(s, F_SMALL, ix + 66, dy + 3, iw - 72, 12, t, C_GREEN, AL_R);
    ui_text_box(s, F_SMALL, ix + 6, dy + 20, 60, 12, "CUTOFF", HEXC(0xAEB9C0), AL_L);
    gfx_fill(s, ix + 66, dy + 24, iw - 72, 4, HEXC(0x2B3337));
    gfx_fill(s, ix + 66, dy + 24, (cut > 127 ? 127 : cut) * (iw - 72) / 127, 4, C_ACCENT);
    ui_text_box(s, F_SMALL, ix + 6, dy + 37, 60, 12, "AMP", HEXC(0xAEB9C0), AL_L);
    gfx_fill(s, ix + 66, dy + 41, iw - 72, 4, HEXC(0x2B3337));
    gfx_fill(s, ix + 66, dy + 41, (e1 < 0 ? 0 : e1 > 32767 ? 32767 : e1) * (iw - 72) / 32767, 4, C_GREEN);
    Cell c[16];
    int n = build(a, c);
    if (a->sySel >= n) a->sySel = n - 1;
    cells_draw(s, c, n, a->sySel);
}

void syr_input(App *a, In *in)
{
    if (!syrum_host_ready()) {
        if (in->down & (BT_CIR | BT_CRO)) a->overlay = OV_NONE;
        return;
    }
    if (in->down & BT_CIR) {
        close_ed(a);
        return;
    }
    if (in->down & BT_TRI) {
        a->syPage = (a->syPage + 1) % NPAGES;
        a->sySel = 0;
    }
    Cell c[16];
    int n = build(a, c);
    In nav = *in;
    if (in->L || in->R) nav.rep = 0;
    a->sySel = cells_nav(c, n, a->sySel, &nav);
    Cell *k = &c[a->sySel];
    SyrPatch *sp = syrum_patch();
    int d = ui_knob_delta(in, k->mn, k->mx);
    if (d) {
        int v = k->v + d;
        v = v < k->mn ? k->mn : v > k->mx ? k->mx : v;
        if (v != sp->p[k->id]) {
            sp->p[k->id] = (int8_t)v;
            syrum_changed(k->id);
        }
    }
    if (in->down & BT_CRO) audio_hold(a->sel, 0, 100, 1);
    if (in->up & BT_CRO) audio_hold(a->sel, 0, 0, 0);
}
