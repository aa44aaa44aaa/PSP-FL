#include <string.h>
#include "app.h"
#include "mixer.h"
#include "syrum_host.h"
#include "../syrum/presets.h"
#include "../syrum/synth.h"

_Static_assert(sizeof(SyrPatch) <= DSFL_SYR_BYTES, "Syrum patch does not fit the project");

static int s_ready, s_edit;
static uint32_t s_rate, s_tail;

void syrum_lock(void) { app_lock(); }
void syrum_unlock(void) { app_unlock(); }

static void ext_on(int key, int vel) { syrum_note_on(key, vel); }
static void ext_off(int key) { syrum_note_off(key); }
static void ext_all_off(void) { syrum_all_off(); }
static int ext_busy(void) { return s_tail > 0 || syrum_voices() > 0; }
static void ext_render(int16_t *lr, uint32_t n)
{
    syrum_render(lr, (int)n);
    if (syrum_voices()) s_tail = s_rate * 4;
    else s_tail = s_tail > n ? s_tail - n : 0;
}
static void ext_reset(void)
{
    syrum_kill();
    syrum_clear_fx();
    s_tail = 0;
}
static const MixExt k_ext = { ext_on, ext_off, ext_all_off, ext_render, ext_busy, ext_reset };

int syrum_host_ready(void) { return s_ready; }
int syrum_host_wave(int16_t *out, int n)
{
    if (!s_ready) return 0;
    syrum_morph_view(0, out, n);
    return 1;
}
int syrum_host_start(uint32_t rate)
{
    if (s_ready) return 1;
    if (!syrum_init((int)rate, 1)) return 0;
    s_rate = rate;
    s_ready = 1;
    return 1;
}
void syrum_host_set_rate(uint32_t rate)
{
    if (!s_ready || rate == s_rate) return;
    SyrPatch keep = *syrum_patch();
    syrum_init((int)rate, 1);
    syrum_load(&keep);
    s_rate = rate;
}
void syrum_host_attach(const void *mixer)
{
    g_mixExt = &k_ext;
    g_mixExtOwner = mixer;
}
void syrum_host_default_patch(Project *p)
{
    SyrPatch d;
    syrum_preset_get(0, &d);
    memset(p->syrum, 0, sizeof(p->syrum));
    memcpy(p->syrum, &d, sizeof(d));
}
void syrum_host_overload(void)
{
    if (s_ready && syrum_voices()) syrum_overload();
}
void syrum_host_edit(int on) { s_edit = on; }
void syrum_host_sync(Project *p)
{
    if (!s_ready || s_edit || mixer_ext_channel(p) < 0) return;
    SyrPatch *live = syrum_patch();
    if (!((const SyrPatch *)p->syrum)->name[0]) syrum_host_default_patch(p);
    if (memcmp(live, p->syrum, sizeof(SyrPatch))) syrum_load((const SyrPatch *)p->syrum);
}
