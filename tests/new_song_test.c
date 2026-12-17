#include <stdio.h>
#include <string.h>
#include "engine.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static Project P;

int main(void)
{
    /* 1. Empty project keeps default kit sounds + mixer setup, with no steps/notes/clips */
    engine_empty_project(&P);
    CHECK(P.numChannels == DSFL_DEFAULT_CHANNELS, "expected %d channels, got %d", DSFL_DEFAULT_CHANNELS, P.numChannels);
    CHECK(strcmp(P.ch[0].name, "Kick") == 0, "ch0 is Kick");
    CHECK(strcmp(P.ch[1].name, "Clap") == 0, "ch1 is Clap");
    CHECK(strcmp(P.ch[2].name, "Hat") == 0, "ch2 is Hat");
    CHECK(strcmp(P.ch[3].name, "Snare") == 0, "ch3 is Snare");
    CHECK(strcmp(P.ch[4].name, "Perc") == 0, "ch4 is Perc");
    CHECK(P.ch[0].kit == KIT_KICK && P.ch[2].kit == KIT_HAT, "kit defaults preserved");
    CHECK(P.bpm == 140 && P.mix[1].send == 12 && P.mix[3].rev == 30, "mixer defaults preserved");
    CHECK(P.noteCount == 0, "no notes in empty project");
    CHECK(engine_song_bars(&P) == 0, "no playlist clips in empty project");
    for (int pt = 0; pt < DSFL_PATTERNS; pt++)
        CHECK(engine_pattern_empty(&P, pt), "pattern %d should be empty", pt);

    /* 2. Default demo project still populates Beat pattern and playlist clips */
    engine_default_project(&P);
    CHECK(strcmp(P.pat[0].name, "Beat") == 0, "demo pattern named Beat");
    CHECK(!engine_pattern_empty(&P, 0), "demo pattern has steps");
    CHECK(engine_song_bars(&P) > 0, "demo project has playlist clips");

    printf(fails ? "%d FAILED\n" : "new_song_test OK\n", fails);
    return fails != 0;
}
