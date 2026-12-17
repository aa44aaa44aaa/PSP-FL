#include <stdio.h>
#include <string.h>
#include "pfl.h"
#include "app.h"
#include "skin.h"

static const char *const k_name[SKIN_COUNT] = { "Classic", "Dark", "Game Boy", "Candy", "My Theme" };
static const char *const k_roleLabel[ROLE_COUNT] = { "Background", "Panels", "Text", "Accent", "Steps", "Meters" };
static const int k_order[SKIN_COUNT] = { SKIN_CLASSIC, SKIN_DARK, SKIN_CANDY, SKIN_GAMEBOY, SKIN_MINE };

#define TD_W 352
#define TD_H 206
#define TD_X ((GW - TD_W) / 2)
#define TD_Y (TB_H + 8)
#define TL_X (TD_X + 8)
#define TL_W 118
#define TR_X (TD_X + 134)
#define TR_W (TD_W - 142)
#define T_RH 18
#define R_RH 16
#define SW_W 22
#define SW_H 12
#define SW_GAP 4

static int s_zone, s_row, s_role, s_sw;

static Col raw(uint32_t rgb) { return (Col)(HEXC(rgb) & 0x7FFF); }

uint32_t theme_role_now(int id, int role) { return id == SKIN_MINE ? skin_mine(role) : skin_role(id, role); }

void theme_open(App *a)
{
    a->overlay = OV_THEME;
    s_zone = 0;
    s_row = 0;
    for (int i = 0; i < SKIN_COUNT; i++)
        if (k_order[i] == skin_get()) s_row = i;
}

static void chip(Surf *s, int x, int y, int w, int h, uint32_t rgb, int focus)
{
    gfx_fill(s, x, y, w, h, raw(0x101316));
    gfx_fill(s, x + 1, y + 1, w - 2, h - 2, raw(rgb));
    if (focus) ui_focus(s, x - 2, y - 2, w + 4, h + 4);
    audit_obj(x, y, w, h, "(swatch)");
}

void theme_draw(App *a, Surf *s)
{
    (void)a;
    ui_dialog(s, TD_X, TD_Y, TD_W, TD_H, "Theme");
    int y0 = TD_Y + TITLE_H + 6;

    for (int i = 0; i < SKIN_COUNT; i++) {
        int id = k_order[i], y = y0 + i * T_RH, cur = i == s_row, on = id == skin_get();
        if (cur && s_zone == 0) gfx_fill(s, TL_X, y, TL_W, T_RH - 1, HEXC(0x4A555C));
        ui_text_box(s, F_SMALL, TL_X + 6, y, 62, T_RH - 1, k_name[id], on ? HEXC(0xFFC27A) : C_TEXT, AL_L);
        for (int k = 0; k < 3; k++) {
            static const int rl[3] = { ROLE_BG, ROLE_PANEL, ROLE_ACCENT };
            chip(s, TL_X + 72 + k * 14, y + 4, 12, 9, theme_role_now(id, rl[k]), 0);
        }
    }
    gfx_vline(s, TR_X - 5, y0, TD_H - TITLE_H - 14, C_LINE);
    audit_line(TR_X - 5, y0, 1, TD_H - TITLE_H - 14, "theme divider");

    int mine = skin_get() == SKIN_MINE;
    ui_text_box(s, F_SMALL, TR_X, y0, TR_W, 14, mine ? "My Theme colours" : "Pick My Theme to edit its colours",
        mine ? C_TEXT : HEXC(0x9AA6AD), AL_L);
    for (int r = 0; r < ROLE_COUNT; r++) {
        int y = y0 + 16 + r * R_RH, cur = mine && s_zone >= 1 && r == s_role;
        if (cur && s_zone == 1) gfx_fill(s, TR_X, y, TR_W, R_RH - 1, HEXC(0x4A555C));
        ui_text_box(s, F_SMALL, TR_X + 6, y, 100, R_RH - 1, k_roleLabel[r], !mine ? HEXC(0x7E8A91) : cur ? HEXC(0xFFC27A) : C_TEXT, AL_L);
        chip(s, TR_X + TR_W - 46, y + 3, 40, 9, skin_mine(r), 0);
    }
    int gy = y0 + 16 + ROLE_COUNT * R_RH + 6;
    int gx = TR_X + (TR_W - (8 * SW_W + 7 * SW_GAP)) / 2;
    for (int i = 0; i < SKIN_SWATCHES; i++) {
        int x = gx + (i % 8) * (SW_W + SW_GAP), y = gy + (i / 8) * (SW_H + SW_GAP);
        chip(s, x, y, SW_W, SW_H, k_swatch[i], mine && s_zone == 2 && i == s_sw);
    }
}

static void save_close(App *a)
{
    settings_save();
    a->overlay = OV_NONE;
}

void theme_input(App *a, In *in)
{
    if (s_zone == 0) {
        int moved = 0;
        if (in->rep & BT_UP) s_row = (s_row + SKIN_COUNT - 1) % SKIN_COUNT, moved = 1;
        if (in->rep & BT_DOWN) s_row = (s_row + 1) % SKIN_COUNT, moved = 1;
        if (moved) {
            skin_set(k_order[s_row]);
            g_set.theme = k_order[s_row];
            char m[48];
            snprintf(m, sizeof(m), "Theme: %s", k_name[k_order[s_row]]);
            app_status(a, m);
        }
        if ((in->down & (BT_CRO | BT_RIGHT)) && k_order[s_row] == SKIN_MINE) s_zone = 1;
        else if (in->down & BT_CRO) save_close(a);
        if (in->down & BT_CIR) save_close(a);
        return;
    }
    if (s_zone == 1) {
        if (in->rep & BT_UP) s_role = (s_role + ROLE_COUNT - 1) % ROLE_COUNT;
        if (in->rep & BT_DOWN) s_role = (s_role + 1) % ROLE_COUNT;
        if (in->down & BT_CRO) {
            s_zone = 2;
            s_sw = 0;
            for (int i = 0; i < SKIN_SWATCHES; i++)
                if (k_swatch[i] == skin_mine(s_role)) s_sw = i;
        }
        if (in->down & BT_SQU) {
            skin_copy_to_mine(SKIN_CLASSIC);
            skin_set(SKIN_MINE);
            app_status(a, "My Theme: back to Classic colours");
        }
        if (in->down & (BT_CIR | BT_LEFT)) s_zone = 0;
        return;
    }
    if (in->rep & BT_LEFT) s_sw = (s_sw + SKIN_SWATCHES - 1) % SKIN_SWATCHES;
    if (in->rep & BT_RIGHT) s_sw = (s_sw + 1) % SKIN_SWATCHES;
    if (in->rep & BT_UP) s_sw = (s_sw + SKIN_SWATCHES - 8) % SKIN_SWATCHES;
    if (in->rep & BT_DOWN) s_sw = (s_sw + 8) % SKIN_SWATCHES;
    if (in->down & BT_CRO) {
        skin_set_mine(s_role, k_swatch[s_sw]);
        s_zone = 1;
    }
    if (in->down & BT_CIR) s_zone = 1;
}

int theme_zone(void) { return s_zone; }
