#include <stdio.h>
#include <string.h>
#include "pfl.h"
#include "app.h"
#include "audio_ds.h"

#define PK_X 3
#define PK_W 80
#define PK_RH 13
#define TH_X 85
#define TH_W 58
#define PL_GX 145
#define PL_GW 320
#define PL_RY IN_Y
#define PL_Y (IN_Y + 11)
#define PL_RH 20
#define PL_TVIS 10
#define PK_VIS 16
#define PL_BW 16
#define PL_VIS 20

static int clip_here(App *a) { return engine_clip_at(&a->proj, a->plTrack, a->plBar); }

static struct {
    uint32_t frame;
    int valid;
    uint64_t hit[DSFL_PATTERNS][DSFL_CHANNELS];
    int16_t lo[DSFL_PATTERNS], hi[DSFL_PATTERNS], count[DSFL_PATTERNS], first[DSFL_PATTERNS + 1];
    int16_t order[DSFL_MAX_NOTES];
    int16_t firstClip[DSFL_PL_TRACKS];
} s_pv;

static void preview_build(const Project *p, uint32_t frame)
{
    if (s_pv.valid && s_pv.frame == frame) return;
    s_pv.valid = 1;
    s_pv.frame = frame;
    memset(s_pv.hit, 0, sizeof(s_pv.hit));
    memset(s_pv.count, 0, sizeof(s_pv.count));
    for (int q = 0; q < DSFL_PATTERNS; q++) s_pv.lo[q] = 127, s_pv.hi[q] = 0;
    for (int q = 0; q < DSFL_PATTERNS; q++) {
        const Pattern *pt = &p->pat[q];
        int len = pt->lenSteps ? pt->lenSteps : 16;
        for (int c = 0; c < p->numChannels; c++)
            for (int st = 0; st < len; st++)
                if (pt->steps[c][st].on) s_pv.hit[q][c] |= 1ull << st;
    }
    for (int i = 0; i < p->noteCount; i++) {
        const Note *n = &p->notes[i];
        if (n->pat >= DSFL_PATTERNS || n->ch >= DSFL_CHANNELS) continue;
        int st = n->start / DSFL_TICKS_PER_STEP;
        if (st < 64) s_pv.hit[n->pat][n->ch] |= 1ull << st;
        s_pv.count[n->pat]++;
        if (n->key < s_pv.lo[n->pat]) s_pv.lo[n->pat] = n->key;
        if (n->key > s_pv.hi[n->pat]) s_pv.hi[n->pat] = n->key;
    }
    s_pv.first[0] = 0;
    for (int q = 0; q < DSFL_PATTERNS; q++) s_pv.first[q + 1] = (int16_t)(s_pv.first[q] + s_pv.count[q]);
    int16_t fill[DSFL_PATTERNS];
    memcpy(fill, s_pv.first, sizeof(fill));
    for (int i = 0; i < p->noteCount; i++)
        if (p->notes[i].pat < DSFL_PATTERNS) s_pv.order[fill[p->notes[i].pat]++] = (int16_t)i;
    for (int t = 0; t < DSFL_PL_TRACKS; t++) s_pv.firstClip[t] = -1;
    for (int i = 0; i < DSFL_MAX_CLIPS; i++) {
        const Clip *c = &p->clips[i];
        if (!c->used || c->track >= DSFL_PL_TRACKS) continue;
        int16_t *b = &s_pv.firstClip[c->track];
        if (*b < 0 || c->bar < p->clips[*b].bar) *b = (int16_t)i;
    }
}

static void mini(Surf *s, const Project *p, int pat, int x, int y, int w, int h, int bars)
{
    const Pattern *pt = &p->pat[pat];
    int len = pt->lenSteps ? pt->lenSteps : 16, total = bars * 16;
    int used[DSFL_CHANNELS], rows = 0;
    for (int c = 0; c < p->numChannels && rows < 6; c++)
        if (p->notesIn[pat][c] > 0 || s_pv.hit[pat][c]) used[rows++] = c;
    if (!rows || w < 4) return;
    Col ink = HEXC(0x1E2427);
    int notes = s_pv.count[pat], lo = s_pv.lo[pat], hi = s_pv.hi[pat];
    if (rows == 1 && notes && hi > lo) {
        int span = hi - lo;
        for (int rep = 0; rep * len < total; rep++)
            for (int k = s_pv.first[pat]; k < s_pv.first[pat + 1]; k++) {
                const Note *n = &p->notes[s_pv.order[k]];
                int st = rep * len + n->start / DSFL_TICKS_PER_STEP;
                if (st >= total) continue;
                int nl = (n->len + DSFL_TICKS_PER_STEP - 1) / DSFL_TICKS_PER_STEP;
                int x0 = x + st * w / total, x1 = x + (st + (nl < 1 ? 1 : nl)) * w / total;
                if (x1 > x + w) x1 = x + w;
                int ny = y + (h - 2) - (n->key - lo) * (h - 2) / span;
                gfx_fill(s, x0, ny, x1 - x0 > 1 ? x1 - x0 - 1 : 1, 2, ink);
            }
        return;
    }
    int rh = h / rows < 1 ? 1 : h / rows;
    int bw = w / total > 1 ? w / total - 1 : 1, bh = rh > 3 ? 3 : rh, by = rh > 3 ? (rh - 3) / 2 : 0;
    for (int r = 0; r < rows; r++) {
        uint64_t m = s_pv.hit[pat][used[r]];
        for (int st = 0; st < total; st++)
            if ((m >> (st % len)) & 1) gfx_fill(s, x + st * w / total, y + r * rh + by, bw, bh, ink);
    }
}

static void track_name(const Project *p, int t, char *b, int n)
{
    if (p->trackName[t][0]) {
        snprintf(b, n, "%s", p->trackName[t]);
        return;
    }
    int best = s_pv.firstClip[t];
    if (best < 0) {
        snprintf(b, n, "Track %d", t + 1);
        return;
    }
    const Clip *c = &p->clips[best];
    const char *nm = (c->flags & CLIP_AUDIO) ? p->ch[c->pat].name : p->pat[c->pat].name;

    char t2[16];
    snprintf(t2, sizeof(t2), "%s", nm);
    int L = (int)strlen(t2);
    if (L > 2 && t2[L - 2] == ' ' && t2[L - 1] >= 'A' && t2[L - 1] <= 'D') t2[L - 2] = 0;
    snprintf(b, n, "%s", t2);
}

static Col clip_col(const Project *p, const Clip *c) { return (c->flags & CLIP_AUDIO) ? HEXC(0x4E7A8C) : PAT_COL(p->pat[c->pat].color); }

void pl_draw(App *a, Surf *s)
{
    Project *p = &a->proj;
    preview_build(p, (uint32_t)a->frame);
    char b[48], right[48];
    snprintf(right, sizeof(right), "song %d bars   plays from bar %d", engine_song_bars(p), p->playFrom + 1);
    ui_window(s, WIN_X, WIN_Y, WIN_W, WIN_H, "Playlist - Arrangement", right);
    if (a->tr.playing && p->songMode) {
        int bar = a->tr.bar;
        if (bar >= a->plScroll + PL_VIS - 1 || bar < a->plScroll) {
            int last = engine_song_bars(p) - PL_VIS + 1;
            a->plScroll = bar - 1;
            if (a->plScroll > last) a->plScroll = last;
            if (a->plScroll > DSFL_PL_BARS - PL_VIS) a->plScroll = DSFL_PL_BARS - PL_VIS;
            if (a->plScroll < 0) a->plScroll = 0;
        }
    }

    gfx_fill(s, PK_X, IN_Y, PK_W, IN_B - IN_Y + 1, C_WINBG2);
    int pk0 = a->plBrush - PK_VIS / 2;
    if (pk0 > DSFL_PATTERNS - PK_VIS) pk0 = DSFL_PATTERNS - PK_VIS;
    if (pk0 < 0) pk0 = 0;
    for (int r = 0; r < PK_VIS; r++) {
        int i = pk0 + r, y = IN_Y + 2 + r * PK_RH, cur = i == a->plBrush, empty = engine_pattern_empty(p, i);
        if (cur) gfx_fill(s, PK_X + 1, y, PK_W - 8, PK_RH, HEXC(0x55626A));
        gfx_fill(s, PK_X + 4, y + 3, 6, 7, empty ? HEXC(0x4A555C) : PAT_COL(p->pat[i].color));
        ui_text_box(s, F_SMALL, PK_X + 13, y, PK_W - 22, PK_RH, ui_fit(F_SMALL, p->pat[i].name, PK_W - 22), cur ? C_TEXT : empty ? HEXC(0x7E8A92) : HEXC(0xC5CED3), AL_L);
    }
    ui_scroll(s, PK_X + PK_W - 6, IN_Y + 2, PK_VIS * PK_RH, pk0, PK_VIS, DSFL_PATTERNS);

    gfx_fill(s, PL_GX, PL_RY, PL_GW, 10, HEXC(0x2B3337));
    for (int i = 0; i < PL_VIS; i++) {
        int bar = a->plScroll + i, x = PL_GX + i * PL_BW;
        if (bar % 4 == 0) {
            snprintf(b, sizeof(b), "%d", bar + 1);
            ui_text_box(s, F_SMALL, x + 5, PL_RY, 20, 10, b, C_TEXT, AL_L);
        } else gfx_vline(s, x, PL_RY + 7, 3, HEXC(0x6E7A82));
    }
    for (int i = 0; i < PL_VIS; i++) {
        int bar = a->plScroll + i;
        if (bar < GB_LANE_BARS && p->gb.lane[bar]) gfx_fill(s, PL_GX + i * PL_BW + 1, PL_RY + 8, PL_BW - 1, 2, HEXC(0xF7A445));
    }
    int pf = p->playFrom - a->plScroll;
    if (pf >= 0 && pf < PL_VIS) {
        gfx_tri(s, PL_GX + pf * PL_BW - 3, PL_RY + 5, 7, 5, 2, C_ACCENT);
        audit_obj(PL_GX + pf * PL_BW - 3, PL_RY + 5, 7, 5, "(play-from marker)");
    }

    for (int t = a->plTScroll; t < a->plTScroll + PL_TVIS; t++) {
        int y = PL_Y + (t - a->plTScroll) * PL_RH, muted = (p->plMute >> t) & 1, cur = t == a->plTrack;
        gfx_round(s, TH_X, y + 1, TH_W, PL_RH - 2, C_LINE);
        audit_border(TH_X, y + 1, TH_W, PL_RH - 2, 1, "track header");
        audit_inside(TH_X + 4, y + PL_RH / 2 - 4, 9, 9, TH_X, y + 1, TH_W, PL_RH - 2, 1, "track led");
        Col ht = cur ? HEXC(0x5F6B72) : HEXC(0x535E65), hb = cur ? HEXC(0x515C63) : HEXC(0x475158);
        if (p->trackColor[t]) {
            Col tc = PAT_COL(p->trackColor[t] - 1);
            ht = gfx_mix(ht, tc, cur ? 11 : 9), hb = gfx_mix(hb, tc, cur ? 9 : 7);
        }
        gfx_grad(s, TH_X + 1, y + 2, TH_W - 2, PL_RH - 4, ht, hb);
        track_name(p, t, b, sizeof(b));
        ui_led(s, TH_X + 8, y + PL_RH / 2, !muted, C_GREEN);
        ui_text_box(s, F_SMALL, TH_X + 15, y + 1, TH_W - 17, PL_RH - 2, ui_fit(F_SMALL, b, TH_W - 17), muted ? HEXC(0x8C979E) : C_TEXT, AL_L);
        for (int i = 0; i < PL_VIS; i++) {
            int bar = a->plScroll + i;
            gfx_fill(s, PL_GX + i * PL_BW, y, PL_BW, PL_RH, (bar / 4) & 1 ? HEXC(0x353F46) : HEXC(0x3A454C));
            gfx_vline(s, PL_GX + i * PL_BW, y, PL_RH, bar % 4 ? HEXC(0x262E33) : HEXC(0x1E2429));
        }
        gfx_hline(s, PL_GX, y + PL_RH - 1, PL_GW, HEXC(0x22292E));
    }
    for (int i = 0; i < DSFL_MAX_CLIPS; i++) {
        Clip *c = &p->clips[i];
        if (!c->used) continue;
        int bars = engine_clip_bars(p, c);
        if (c->bar + bars <= a->plScroll || c->bar >= a->plScroll + PL_VIS) continue;
        if (c->track < a->plTScroll || c->track >= a->plTScroll + PL_TVIS) continue;
        int x0 = PL_GX + (c->bar - a->plScroll) * PL_BW, x1 = x0 + bars * PL_BW;
        int cx0 = x0 < PL_GX ? PL_GX : x0, cx1 = x1 > PL_GX + PL_GW ? PL_GX + PL_GW : x1;
        int y = PL_Y + (c->track - a->plTScroll) * PL_RH, audio = (c->flags & CLIP_AUDIO) != 0;
        Col col = clip_col(p, c);
        gfx_round(s, cx0, y + 1, cx1 - cx0, PL_RH - 2, gfx_mix(col, HEXC(0x000000), 6));
        gfx_fill(s, cx0 + 1, y + 2, cx1 - cx0 - 2, 10, col);
        gfx_fill(s, cx0 + 1, y + 12, cx1 - cx0 - 2, PL_RH - 15, gfx_mix(col, HEXC(0xFFFFFF), 5));
        const char *nm = audio ? p->ch[c->pat].name : p->pat[c->pat].name;
        if (cx1 - cx0 > 16) ui_text_box(s, F_SMALL, cx0 + 3, y + 2, cx1 - cx0 - 6, 10, ui_fit(F_SMALL, nm, cx1 - cx0 - 6), HEXC(0x14191B), AL_L);
        if (audio) {
            const int8_t *w = audio_wave(c->pat);
            if (w) ui_wave16_slice(s, cx0 + 1, y + 12, cx1 - cx0 - 2, PL_RH - 15, w, x0 + 1, x1 - x0 - 2,
                (uint32_t)c->off << 8, (uint32_t)bars << 8, act_audio_real_bars_q8(a, c->pat), HEXC(0x1E3440));
        } else if (x0 >= PL_GX && x1 <= PL_GX + PL_GW) mini(s, p, c->pat, x0 + 2, y + 13, x1 - x0 - 4, PL_RH - 17, bars);
    }

    for (int i = 0; i < DSFL_AUTOS; i++) {
        const AutoClip *c = &p->autos[i];
        if (!c->used) continue;
        if (c->bar + c->len <= a->plScroll || c->bar >= a->plScroll + PL_VIS) continue;
        if (c->track < a->plTScroll || c->track >= a->plTScroll + PL_TVIS) continue;
        int x0 = PL_GX + (c->bar - a->plScroll) * PL_BW, x1 = x0 + c->len * PL_BW;
        int cx0 = x0 < PL_GX ? PL_GX : x0, cx1 = x1 > PL_GX + PL_GW ? PL_GX + PL_GW : x1;
        int y = PL_Y + (c->track - a->plTScroll) * PL_RH;
        Col col = p->trackColor[c->track] ? PAT_COL(p->trackColor[c->track] - 1) : HEXC(0x6E9C7E);
        gfx_round(s, cx0, y + 1, cx1 - cx0, PL_RH - 2, gfx_mix(col, HEXC(0x000000), 6));
        gfx_fill(s, cx0 + 1, y + 2, cx1 - cx0 - 2, 10, col);
        gfx_fill(s, cx0 + 1, y + 12, cx1 - cx0 - 2, PL_RH - 15, gfx_mix(col, HEXC(0x000000), 9));
        char nm[48];
        engine_auto_name(p, c, nm, sizeof(nm));
        if (cx1 - cx0 > 16) ui_text_box(s, F_SMALL, cx0 + 3, y + 2, cx1 - cx0 - 6, 10, ui_fit(F_SMALL, nm, cx1 - cx0 - 6), HEXC(0x14191B), AL_L);
        int top = y + 13, h = PL_RH - 17, prev = -1;
        for (int x = cx0 + 1; x < cx1 - 1; x++) {
            int yy = top + h - 1 - engine_auto_y(c, (x - x0) * 255 / (x1 - x0 - 1)) * (h - 1) / 255;
            if (prev >= 0) {
                int a0 = prev < yy ? prev : yy, a1 = prev < yy ? yy : prev;
                gfx_vline(s, x, a0, a1 - a0 + 1, gfx_mix(col, HEXC(0xFFFFFF), 12));
            }
            prev = yy;
        }
    }
    if (a->plBar >= a->plScroll && a->plBar < a->plScroll + PL_VIS) {
        int x = PL_GX + (a->plBar - a->plScroll) * PL_BW, y = PL_Y + (a->plTrack - a->plTScroll) * PL_RH;
        int ci = clip_here(a), ai = engine_auto_at(p, a->plTrack, a->plBar);
        int audioBrush = (a->plAudioCh >= 0 && a->plAudioCh < p->numChannels && p->ch[a->plAudioCh].type == CH_SAMPLER) ? a->plAudioCh : -1;
        int w = ci >= 0 ? engine_clip_bars(p, &p->clips[ci]) * PL_BW
            : (audioBrush >= 0 ? act_audio_clip_bars(a, audioBrush) : engine_pattern_bars(p, a->plBrush)) * PL_BW;
        if (ci >= 0) x = PL_GX + (p->clips[ci].bar - a->plScroll) * PL_BW;
        if (ai >= 0 && ci < 0) w = p->autos[ai].len * PL_BW, x = PL_GX + (p->autos[ai].bar - a->plScroll) * PL_BW;
        int r = x + w;
        if (x < PL_GX) x = PL_GX;
        if (r > PL_GX + PL_GW) r = PL_GX + PL_GW;
        w = r - x;
        if (ci < 0 && ai < 0) gfx_blend(s, x + 1, y + 1, w - 1, PL_RH - 2, audioBrush >= 0 ? HEXC(0x4E7A8C) : PAT_COL(p->pat[a->plBrush].color), 5);
        ui_focus(s, x - 1, y, w + 2, PL_RH);
        if (ci >= 0 && a->plBar > p->clips[ci].bar) {
            int rx = PL_GX + (a->plBar - a->plScroll) * PL_BW;
            if (rx > PL_GX && rx < PL_GX + PL_GW) gfx_vline(s, rx, y + 1, PL_RH - 2, C_ACCENT);
        }
    }
    if (a->tr.playing && p->songMode) {
        int x = PL_GX + (a->tr.bar - a->plScroll) * PL_BW + (a->tr.step % 16) * PL_BW / 16;
        if (x >= PL_GX && x < PL_GX + PL_GW) gfx_vline(s, x, PL_RY, PL_Y + PL_TVIS * PL_RH - PL_RY, HEXC(0x9BE070));
    }
    ui_scroll(s, PL_GX + PL_GW + 3, PL_Y, PL_TVIS * PL_RH, a->plTScroll, PL_TVIS, DSFL_PL_TRACKS);
}

static void follow_track(App *a)
{
    if (a->plTrack < a->plTScroll) a->plTScroll = a->plTrack;
    if (a->plTrack >= a->plTScroll + PL_TVIS) a->plTScroll = a->plTrack - PL_TVIS + 1;
}

void pl_input(App *a, In *in)
{
    Project *p = &a->proj;
    int ci = clip_here(a);
    if (in->R) {
        if (ci >= 0 && (in->down & BT_TRI)) {
            if (a->plBar > p->clips[ci].bar) {
                hist_push(a);
                app_lock();
                int nc = engine_clip_split(p, ci, a->plBar);
                app_unlock();
                if (nc >= 0) {
                    char msg[64];
                    snprintf(msg, sizeof(msg), "Cut clip at bar %d (L+\x0F undo)", a->plBar + 1);
                    app_status(a, msg);
                } else app_status(a, "Playlist is full");
            } else app_status(a, "Move inside the clip to cut it");
            return;
        }
        if (ci >= 0 && (in->rep & (BT_LEFT | BT_RIGHT | BT_UP | BT_DOWN))) {
            Clip k = p->clips[ci];
            int nb = k.bar + ((in->rep & BT_RIGHT) ? 1 : (in->rep & BT_LEFT) ? -1 : 0);
            int nt = k.track + ((in->rep & BT_DOWN) ? 1 : (in->rep & BT_UP) ? -1 : 0);
            if (nb >= 0 && nt >= 0 && nt < DSFL_PL_TRACKS) {
                hist_push(a);
                app_lock();
                int r = engine_clip_place(p, &k, nt, nb, ci);
                app_unlock();
                if (r >= 0) {
                    a->plBar += nb - k.bar;
                    a->plTrack = nt;
                    follow_track(a);
                }
            }
        }
        return;
    }
    if (in->L) {
        if (in->rep & BT_UP) a->plBrush = (a->plBrush + DSFL_PATTERNS - 1) % DSFL_PATTERNS;
        if (in->rep & BT_DOWN) a->plBrush = (a->plBrush + 1) % DSFL_PATTERNS;
        if (in->rep & (BT_UP | BT_DOWN)) act_set_pattern(a, a->plBrush);
        if ((in->down & BT_TRI) && a->plBar < GB_LANE_BARS) {
            hist_push(a);
            uint8_t *l = &p->gb.lane[a->plBar];
            *l = *l ? 0 : (uint8_t)(p->gb.timeSlot + 1);
            char b[64];
            if (*l) snprintf(b, sizeof(b), "Gross Beat \"%s\" in bar %d", gb_slot_name(&p->gb, 0, *l - 1), a->plBar + 1);
            else snprintf(b, sizeof(b), "Gross Beat off in bar %d", a->plBar + 1);
            app_status(a, b);
            audio_gb_prepare();
        }
        if (in->down & BT_CRO) {
            p->playFrom = (uint16_t)a->plBar;
            app_status(a, "Song plays from here");
        }
        if (in->down & BT_CIR) {
            hist_push(a);
            p->plMute ^= (uint16_t)(1u << a->plTrack);
        }
        return;
    }
    if (in->rep & BT_UP) a->plTrack = (a->plTrack + DSFL_PL_TRACKS - 1) % DSFL_PL_TRACKS;
    if (in->rep & BT_DOWN) a->plTrack = (a->plTrack + 1) % DSFL_PL_TRACKS;
    follow_track(a);
    if (in->rep & BT_LEFT && a->plBar > 0) a->plBar--;
    if (in->rep & BT_RIGHT && a->plBar < DSFL_PL_BARS - 1) a->plBar++;
    if (a->plBar < a->plScroll + 1 && a->plScroll > 0) a->plScroll = a->plBar > 0 ? a->plBar - 1 : 0;
    if (a->plBar > a->plScroll + PL_VIS - 3) a->plScroll = a->plBar - PL_VIS + 3;
    if (a->plScroll > DSFL_PL_BARS - PL_VIS) a->plScroll = DSFL_PL_BARS - PL_VIS;
    ci = clip_here(a);
    int ai = ci < 0 ? engine_auto_at(p, a->plTrack, a->plBar) : -1;
    if (ai >= 0) {
        if (in->down & BT_CRO) auto_edit(a, ai);
        if (in->down & BT_CIR) {
            hist_push(a);
            app_lock();
            p->autos[ai].used = 0;
            app_unlock();
            app_status(a, "Automation clip deleted");
        }
        if (in->down & BT_TRI) {
        if (ci >= 0 && (p->clips[ci].flags & CLIP_AUDIO)) clipmenu_open(a, ci);
        else patmenu_open(a);
    }
        if (in->stickX) {
            static int acc;
            acc += in->stickX;
            if (acc >= 3 || acc <= -3) {
                AutoClip *c = &p->autos[ai];
                int len = c->len + (acc > 0 ? 1 : -1), end = c->bar + len - 1;
                acc = 0;
                if (len >= 1 && len <= 64 && end < DSFL_PL_BARS && (acc < 0 || len < c->len ||
                    (engine_clip_at(p, c->track, end) < 0 && (engine_auto_at(p, c->track, end) < 0 || engine_auto_at(p, c->track, end) == ai)))) {
                    hist_push(a);
                    app_lock();
                    c->len = (uint8_t)len;
                    app_unlock();
                }
            }
        }
        return;
    }
    if (in->down & BT_CRO) {
        if (ci >= 0) {
            Clip *c = &p->clips[ci];
            if (!(c->flags & CLIP_AUDIO)) {
                a->plAudioCh = -1;
                a->plBrush = c->pat;
                act_set_pattern(a, c->pat);
            } else {
                audio_trigger(c->pat, 0);
                a->plAudioCh = c->pat;
                char msg[64];
                snprintf(msg, sizeof(msg), "Audio brush: %s (L+\x1E: patterns)", p->ch[c->pat].name);
                app_status(a, msg);
            }
        } else {
            int audioBrush = (a->plAudioCh >= 0 && a->plAudioCh < p->numChannels && p->ch[a->plAudioCh].type == CH_SAMPLER) ? a->plAudioCh : -1;
            int r = 0, nb = audioBrush >= 0 ? act_audio_clip_bars(a, audioBrush) : engine_pattern_bars(p, a->plBrush);
            for (int b = 0; b < nb; b++)
                if (engine_auto_at(p, a->plTrack, a->plBar + b) >= 0) r = -1;
            if (r == 0) {
                hist_push(a);
                app_lock();
                r = audioBrush >= 0 ? engine_clip_add_audio(p, a->plTrack, a->plBar, audioBrush, nb)
                                    : engine_clip_add(p, a->plTrack, a->plBar, a->plBrush);
                app_unlock();
            }
            if (r < 0) app_status(a, "No room for the clip here");
            else a->plBar += nb - 1;
        }
    }
    if ((in->down & BT_CIR) && ci >= 0) {
        hist_push(a);
        app_lock();
        engine_clip_remove(p, ci);
        app_unlock();
    }
    if (in->down & BT_TRI) {
        if (ci >= 0 && (p->clips[ci].flags & CLIP_AUDIO)) clipmenu_open(a, ci);
        else patmenu_open(a);
    }
    if (in->stickX && ci >= 0) {
        static int acc;
        acc += in->stickX;
        if (acc >= 3 || acc <= -3) {
            int bars = engine_clip_bars(p, &p->clips[ci]) + (acc > 0 ? 1 : -1);
            acc = 0;
            if (bars >= 1) {
                hist_push(a);
                app_lock();
                engine_clip_resize(p, ci, bars);
                app_unlock();
            }
        }
    }
}
