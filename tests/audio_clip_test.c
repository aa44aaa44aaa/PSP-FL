#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "mixer.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static Project P;
static Mixer M;
static Transport T;

int main(void)
{
    /* Build a 4-bar continuous 440 Hz tone at 120 BPM (1 bar = 2.0 s, 4 bars = 8.0 s) */
    int rate = 44100;
    int barFrames = rate * 2;
    int wavFrames = barFrames * 4;
    int16_t *tone = (int16_t *)malloc((size_t)wavFrames * sizeof(int16_t));
    for (int i = 0; i < wavFrames; i++)
        tone[i] = (int16_t)(16000.0 * sin(2.0 * M_PI * 440.0 * i / rate));

    engine_default_project(&P);
    P.bpm = 120;
    P.songMode = 1;
    P.numChannels = 1;
    P.ch[0].type = CH_SAMPLER;
    P.ch[0].kit = KIT_NONE;
    P.ch[0].vol = 100;
    P.ch[0].mixTrack = 0;
    P.ch[0].srcBpm = 0;
    P.mix[0].vol = 100;
    P.clipThresh = 100;
    for (int i = 0; i < DSFL_MAX_CLIPS; i++) P.clips[i].used = 0;

    /* Place 4-bar audio clip at track 0, bar 0 */
    int ci = engine_clip_add_audio(&P, 0, 0, 0, 4);
    CHECK(ci >= 0, "added 4-bar audio clip");

    /* 1. Split at bar 1 -> clip0 (bar 0, len 1, off 0) and clip1 (bar 1, len 3, off 1) */
    int c2 = engine_clip_split(&P, ci, 1);
    CHECK(c2 >= 0, "split at bar 1");
    CHECK(P.clips[ci].bar == 0 && P.clips[ci].len == 1 && P.clips[ci].off == 0, "left piece bar=0 len=1 off=0");
    CHECK(P.clips[c2].bar == 1 && P.clips[c2].len == 3 && P.clips[c2].off == 1, "right piece bar=1 len=3 off=1");

    /* 2. Trim start +1 / -1 on right piece */
    CHECK(engine_clip_trim_start(&P, c2, 1) == 1, "trim start +1");
    CHECK(P.clips[c2].bar == 2 && P.clips[c2].len == 2 && P.clips[c2].off == 2, "trimmed bar=2 len=2 off=2");
    CHECK(engine_clip_trim_start(&P, c2, -1) == 1, "untrim start -1");
    CHECK(P.clips[c2].bar == 1 && P.clips[c2].len == 3 && P.clips[c2].off == 1, "untrimmed bar=1 len=3 off=1");

    /* 3. Delete right piece and add a silent pattern marker at bar 1 so song is 2 bars long */
    engine_clip_remove(&P, c2);
    engine_pattern_clear(&P, 1);
    P.pat[1].lenSteps = 16;
    engine_clip_add(&P, 1, 1, 1);
    engine_rebuild_cache(&P);

    /* Render 2 bars and verify bar 0 is loud and bar 1 (after fade) is silent */
    mixer_init(&M, (uint32_t)rate);
    mixer_set_sample(&M, 0, tone, (uint32_t)wavFrames, (uint32_t)rate);
    mixer_set_clipper(&M, 100, 100);
    transport_start(&T);
    mixer_start_transport(&M);

    int totalFrames = barFrames * 2;
    int16_t *out = (int16_t *)malloc((size_t)totalFrames * 4);
    for (int i = 0; i < totalFrames; i += 256) {
        int n = totalFrames - i < 256 ? totalFrames - i : 256;
        mixer_render(&M, &P, &T, out + i * 2, (uint32_t)n);
    }

    int peakBar0 = 0, peakBar1 = 0;
    for (int i = rate / 4; i < barFrames - rate / 4; i++) {
        int v = abs(out[i * 2]);
        if (v > peakBar0) peakBar0 = v;
    }
    /* Skip first 50 ms of bar 1 to allow click-free release fade */
    for (int i = barFrames + rate / 20; i < totalFrames - 100; i++) {
        int v = abs(out[i * 2]);
        if (v > peakBar1) peakBar1 = v;
    }
    printf("Cut audio clip peak: bar 0 = %d, bar 1 (after cut) = %d\n", peakBar0, peakBar1);
    CHECK(peakBar0 > 5000, "bar 0 should be audible (peak %d)", peakBar0);
    CHECK(peakBar1 < 50, "bar 1 should be silent after cut (peak %d)", peakBar1);

    free(out);
    mixer_free(&M);
    free(tone);
    printf(fails ? "%d FAILED\n" : "audio_clip_test OK\n", fails);
    return fails != 0;
}
