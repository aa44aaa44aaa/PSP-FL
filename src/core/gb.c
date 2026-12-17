#include <math.h>
#include <string.h>
#include "gb.h"
#include "gb_banks.h"

float g_gbTension = 7.25f;

float gb_curve(float u, float t)
{
    if (u <= 0) return 0;
    if (u >= 1) return 1;
    if (t > -0.001f && t < 0.001f) return u;
    float p = exp2f(g_gbTension * fabsf(t));
    return t < 0 ? powf(u, p) : 1.0f - powf(1.0f - u, p);
}

static float table_lookup(const float *ts, const float *ns, int n, float t)
{
    t = fabsf(t);
    if (t >= ts[0]) {
        float k = (log2f(ns[1]) - log2f(ns[0])) / (ts[1] - ts[0]);
        return exp2f(log2f(ns[0]) + k * (t - ts[0]));
    }
    for (int i = 1; i < n; i++)
        if (t >= ts[i]) {
            float f = (t - ts[i]) / (ts[i - 1] - ts[i]);
            return exp2f(log2f(ns[i]) + f * (log2f(ns[i - 1]) - log2f(ns[i])));
        }
    float k = (log2f(ns[n - 1]) - log2f(ns[n - 2])) / (ts[n - 1] - ts[n - 2]);
    return exp2f(log2f(ns[n - 1]) + k * (t - ts[n - 1]));
}

int gb_stairs_n(float t)
{
    static const float ts[] = { 0.515f, 0.425f, 0.375f, 0.335f }, ns[] = { 16, 32, 48, 64 };
    int n = (int)(table_lookup(ts, ns, 4, t) + 0.5f);
    return n < 2 ? 2 : n > 256 ? 256 : n;
}

float gb_pulses(float t)
{
    static const float ts[] = { 0.54f, 0.51f, 0.455f, 0.39f }, ns[] = { 12, 16, 24, 32 };
    float n = table_lookup(ts, ns, 4, t);
    return n < 1 ? 1 : n > 512 ? 512 : n;
}

float gb_eval(const GBSlot *s, float x)
{
    const GBPoint *p = s->pts;
    int n = s->n;
    if (n <= 0) return 1;
    if (x <= p[0].x) return p[0].y;
    if (x >= p[n - 1].x) return p[n - 1].y;
    int i = 0;
    while (i + 1 < n && p[i + 1].x <= x) i++;
    const GBPoint *a = &p[i], *b = &p[i + 1];
    float L = b->x - a->x;
    if (L <= 0) return b->y;
    float u = (x - a->x) / L, f;
    switch (b->mode) {
    case GBM_HOLD: return a->y;
    case GBM_STAIRS: {
        int N = gb_stairs_n(b->t), k = (int)(u * N);
        if (k > N - 1) k = N - 1;
        f = (float)k / (float)(N - 1);
        break;
    }
    case GBM_PULSE: {
        float cyc = gb_pulses(b->t) * L / 4.0f, ph = u * cyc;
        ph -= floorf(ph);
        f = ph < 0.5f ? 0.0f : 1.0f;
        break;
    }
    case GBM_WAVE: {
        float N = exp2f((1.0f - fabsf(b->t)) * 8.0f);
        int h = (int)(2.0f * N * L / 4.0f + 0.5f);
        if (h < 1) h = 1;
        f = 0.5f - 0.5f * cosf(3.14159265f * h * u);
        break;
    }
    case GBM_SMOOTH:
        f = u < 0.5f ? 0.5f * gb_curve(2 * u, -fabsf(b->t)) : 1.0f - 0.5f * gb_curve(2 - 2 * u, -fabsf(b->t));
        if (b->t == 0) f = u * u * (3 - 2 * u);
        break;
    default: f = gb_curve(u, b->t); break;
    }
    return a->y + (b->y - a->y) * f;
}

void gb_defaults(GrossBeat *g)
{
    memset(g, 0, sizeof(*g));
    g->mix = 100;
    g->smooth = 20;
}

const char *gb_factory_name(int kind, int idx)
{
    if (idx < 0 || idx >= GB_SLOTS) return "";
    return (kind ? k_gb_volume : k_gb_time)[idx].name;
}

GBEdit *gb_edit_for(GrossBeat *g, int kind, int idx, int create)
{
    for (int i = 0; i < GB_EDITS; i++)
        if (g->edit[i].used && g->edit[i].kind == kind && g->edit[i].idx == idx) return &g->edit[i];
    if (!create) return 0;
    const GBSlot *f = &(kind ? k_gb_volume : k_gb_time)[idx];
    if (f->n > GB_EDIT_PTS) return 0;
    for (int i = 0; i < GB_EDITS; i++)
        if (!g->edit[i].used) {
            GBEdit *e = &g->edit[i];
            memset(e, 0, sizeof(*e));
            e->used = 1, e->kind = (uint8_t)kind, e->idx = (uint8_t)idx, e->n = (uint8_t)f->n;
            strncpy(e->name, f->name, sizeof(e->name) - 1);
            memcpy(e->pts, f->pts, sizeof(GBPoint) * (size_t)f->n);
            return e;
        }
    return 0;
}

int gb_slot_get(const GrossBeat *g, int kind, int idx, GBSlot *out)
{
    if (idx < 0 || idx >= GB_SLOTS) idx = 0;
    for (int i = 0; i < GB_EDITS; i++) {
        const GBEdit *e = &g->edit[i];
        if (e->used && e->kind == kind && e->idx == idx) {
            out->name = e->name;
            out->n = e->n;
            out->pts = e->pts;
            return 1;
        }
    }
    *out = (kind ? k_gb_volume : k_gb_time)[idx];
    return 0;
}

const char *gb_slot_name(const GrossBeat *g, int kind, int idx)
{
    GBSlot s;
    gb_slot_get(g, kind, idx, &s);
    return s.name;
}

int gb_lane_active(const GrossBeat *g)
{
    for (int i = 0; i < GB_LANE_BARS; i++)
        if (g->lane[i]) return 1;
    return 0;
}
