#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "project.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static Project P1, P2;

int main(void)
{
    /* C Major: C D E F G A B (white keys) */
    static const int cMaj[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };
    for (int k = 0; k < 128; k++) {
        CHECK(engine_scale_has(0, SCALE_MAJOR, k) == cMaj[k % 12], "C major key %d", k);
        CHECK(engine_scale_is_root(0, SCALE_MAJOR, k) == (k % 12 == 0), "C major root %d", k);
        CHECK(engine_scale_has(0, SCALE_OFF, k) == 1, "Scale off key %d", k);
        CHECK(engine_scale_is_root(0, SCALE_OFF, k) == 0, "Scale off root %d", k);
    }

    /* D Minor (root=2): D E F G A A# C -> pitch classes 2,4,5,7,9,10,0 */
    static const int dMin[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0 };
    for (int k = 0; k < 128; k++) {
        CHECK(engine_scale_has(2, SCALE_MINOR, k) == dMin[k % 12], "D minor key %d", k);
        CHECK(engine_scale_is_root(2, SCALE_MINOR, k) == (k % 12 == 2), "D minor root %d", k);
    }

    /* F# Phrygian (root=6): intervals 0,1,3,5,7,8,10 -> 6,7,9,11,1,2,4 */
    static const int fsPhr[12] = { 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1 };
    for (int k = 0; k < 12; k++)
        CHECK(engine_scale_has(6, SCALE_PHRYGIAN, 60 + k) == fsPhr[k], "F# phrygian pc %d", k);

    /* Every scale must include its own root (bit 0) and have valid names */
    for (int sc = 0; sc < SCALE_COUNT; sc++) {
        CHECK((engine_scale_mask(sc) & 1) == 1, "scale %d missing root bit", sc);
        CHECK(engine_scale_name(sc)[0] != 0, "scale %d empty name", sc);
        CHECK(engine_scale_short(sc)[0] != 0, "scale %d empty short", sc);
    }

    /* Stepping in C Minor pentatonic (C, D#, F, G, A# -> 0, 3, 5, 7, 10) */
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 60, 1) == 63, "C4 -> D#4");
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 63, 1) == 65, "D#4 -> F4");
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 65, -1) == 63, "F4 -> D#4");
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 63, -1) == 60, "D#4 -> C4");
    /* Boundary clamping: highest note in C Minor pentatonic <= 127 is 127 (G9 = 12*10 + 7) */
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 127, 1) == 127, "top boundary");
    CHECK(engine_scale_step(0, SCALE_MIN_PENT, 0, -1) == 0, "bottom boundary");
    /* Out-of-scale key stepping */
    CHECK(engine_scale_step(0, SCALE_MAJOR, 61, 1) == 62, "C#4 step up -> D4");
    CHECK(engine_scale_step(0, SCALE_MAJOR, 61, -1) == 60, "C#4 step down -> C4");
    /* Scale OFF stepping is chromatic */
    CHECK(engine_scale_step(0, SCALE_OFF, 60, 1) == 61, "off step up");
    CHECK(engine_scale_step(0, SCALE_OFF, 60, -1) == 59, "off step down");

    /* Snapping to nearest in-scale key */
    CHECK(engine_scale_snap(0, SCALE_MAJOR, 60) == 60, "C4 snaps to C4");
    CHECK(engine_scale_snap(0, SCALE_MAJOR, 61) == 60, "C#4 snaps to C4");
    CHECK(engine_scale_snap(0, SCALE_MIN_PENT, 62) == 63, "D4 snaps to D#4 (dist 1 < 2)");
    CHECK(engine_scale_snap(0, SCALE_MIN_PENT, 61) == 60, "C#4 snaps to C4 (dist 1 < 2)");

    /* Project serialization round-trip with SCAL chunk */
    engine_default_project(&P1);
    CHECK(P1.scaleRoot == 0 && P1.scaleType == SCALE_OFF && P1.scaleSnap == 0, "default scale off");

    P1.scaleRoot = 6;
    P1.scaleType = SCALE_PHRYGIAN;
    P1.scaleSnap = 1;
    uint8_t *buf = (uint8_t *)malloc(PROJECT_MAX_SIZE);
    CHECK(buf != NULL, "alloc project buffer");
    uint32_t sz = project_serialize(&P1, buf, PROJECT_MAX_SIZE);
    CHECK(sz > 0, "serialize with scale");
    ProjectResult r = project_deserialize(&P2, buf, sz);
    CHECK(r == PRJ_OK, "deserialize with scale (%d)", (int)r);
    CHECK(P2.scaleRoot == 6 && P2.scaleType == SCALE_PHRYGIAN && P2.scaleSnap == 1,
        "roundtrip scale got %u %u %u", P2.scaleRoot, P2.scaleType, P2.scaleSnap);

    /* Round-trip when scale is default (Off) should omit SCAL chunk and load as Off */
    engine_default_project(&P1);
    sz = project_serialize(&P1, buf, PROJECT_MAX_SIZE);
    CHECK(sz > 0, "serialize default");
    P2.scaleRoot = 9;
    P2.scaleType = SCALE_BLUES;
    P2.scaleSnap = 1;
    r = project_deserialize(&P2, buf, sz);
    CHECK(r == PRJ_OK, "deserialize default");
    CHECK(P2.scaleRoot == 0 && P2.scaleType == SCALE_OFF && P2.scaleSnap == 0,
        "default reset got %u %u %u", P2.scaleRoot, P2.scaleType, P2.scaleSnap);

    free(buf);
    printf(fails ? "%d FAILED\n" : "scale_test OK\n", fails);
    return fails != 0;
}
