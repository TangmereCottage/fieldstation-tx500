// Tests for the clear-frequency finder, fed with made-up slots.
#include "TX500FT8GapFinder.h"

#include <stdio.h>
#include <stdlib.h>

static void check(int condition, const char *message) {
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

#define BINS 4096
#define SPAN 3000.0f

// A waterfall row of noise with signals 50 Hz wide starting at the given frequencies.
static void row(float *levels, const float *signals, int count) {
    for (int i = 0; i < BINS; ++i) levels[i] = 0.015f;
    for (int s = 0; s < count; ++s)
        for (int i = (int)(signals[s] / SPAN * BINS); i <= (int)((signals[s] + 50.0f) / SPAN * BINS) && i < BINS; ++i)
            levels[i] = 0.5f;
}

// One whole slot: forty rows of waterfall, closed, then its decodes.
static void slot(ft8gap_t *g, int parity, const float *energy, int energy_count,
                 const float *decodes, int decode_count, int usable) {
    static float levels[BINS];
    row(levels, energy, energy_count);
    for (int r = 0; r < 40; ++r) ft8gap_add_spectrum(g, levels, BINS, SPAN);
    ft8gap_close_slot(g, parity, usable);
    ft8gap_add_decodes(g, parity, decodes, decode_count);
}

static int inside(const ft8gap_gap_t *gap, float low, float high) {
    return gap->tx_hz >= low && gap->tx_hz + 50.0f <= high;
}

int main(void) {
    ft8gap_t g;
    ft8gap_gap_t gaps[3];
    ft8gap_reset(&g);

    // Nothing heard yet: no advice.
    check(ft8gap_find(&g, -1, 400, 2300, gaps, 3) == 0, "no suggestion before anything is heard");
    slot(&g, 0, NULL, 0, NULL, 0, 1);
    check(ft8gap_find(&g, 0, 400, 2300, gaps, 3) == 0, "one slot is not enough to go on");
    check(ft8gap_find(&g, -1, 400, 2300, gaps, 3) == 0, "for either kind of slot, both kinds must have been heard");

    // A band busy everywhere from 400 to 2400 except 1000 to 1200 and 1700 to 1790.
    ft8gap_reset(&g);
    float busy[40]; int n = 0;
    for (float f = 400; f <= 2400; f += 50) {
        if (f >= 1000 && f < 1200) continue;
        if (f >= 1700 && f < 1790) continue;
        busy[n++] = f;
    }
    // Signals are 50 Hz wide: the one at 950 ends at 1000 and the one at 1650 ends at 1700.
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, busy, n, NULL, 0, 1);
    int found = ft8gap_find(&g, 0, 400, 2300, gaps, 3);
    check(found == 2, "two quiet stretches are found in a busy band");
    check(gaps[0].clear && inside(&gaps[0], 1000, 1200), "the widest quiet stretch comes first");
    check(gaps[1].clear && inside(&gaps[1], 1700, 1800), "the narrower one comes second");
    check(gaps[0].tx_hz - gaps[0].low_hz >= 10 && gaps[0].high_hz - (gaps[0].tx_hz + 50) >= 10,
          "the signal sits inside the stretch with room either side");

    // Decodes count even where the waterfall shows nothing: a weak station at 1100.
    float weak[] = {1100.0f};
    slot(&g, 0, busy, n, weak, 1, 1);
    slot(&g, 1, busy, n, NULL, 0, 1);
    found = ft8gap_find(&g, 0, 400, 2300, gaps, 3);
    check(found >= 1 && !(gaps[0].tx_hz + 50 > 1090 && gaps[0].tx_hz < 1160),
          "a decoded station is avoided even with no energy on the waterfall");

    // The two kinds of slot are kept apart: a station that sends only in odd slots
    // does not spoil its frequency for a station sending in even ones.
    ft8gap_reset(&g);
    float all[60]; int m = 0;
    for (float f = 300; f <= 2450; f += 50) all[m++] = f;      // wall to wall
    float all_but[60]; int k = 0;
    for (float f = 300; f <= 2450; f += 50) if (f < 1500 || f >= 1600) all_but[k++] = f;
    for (int i = 0; i < 4; ++i) {
        slot(&g, 0, all_but, k, NULL, 0, 1);   // even slots: quiet from 1500 to 1600
        slot(&g, 1, all, m, NULL, 0, 1);       // odd slots: nothing quiet
    }
    found = ft8gap_find(&g, 0, 400, 2300, gaps, 3);
    check(found == 1 && gaps[0].clear && inside(&gaps[0], 1500, 1600), "even slots: the quiet place is found");
    found = ft8gap_find(&g, 1, 400, 2300, gaps, 3);
    check(found == 1 && !gaps[0].clear, "odd slots: nothing is quiet, and the suggestion says so");
    found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
    check(found == 1 && !gaps[0].clear, "either kind: a place must be quiet in both to count as clear");

    // A slot this station transmitted in says nothing about the band, and is not remembered.
    ft8gap_reset(&g);
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, busy, n, NULL, 0, 1);
    int before = g.count;
    slot(&g, 0, NULL, 0, NULL, 0, 0);   // our own transmission: the waterfall showed nothing but us
    check(g.count == before, "a slot of our own transmission is not remembered");
    found = ft8gap_find(&g, 0, 400, 2300, gaps, 3);
    check(found == 2 && inside(&gaps[0], 1000, 1200), "and the advice is unchanged by it");

    // Old slots are forgotten: a station that has gone stops blocking its frequency.
    ft8gap_reset(&g);
    float one[] = {1500.0f};
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, one, 1, NULL, 0, 1);
    found = ft8gap_find(&g, 0, 1480, 1520, gaps, 3);
    check(found == 1 && !gaps[0].clear, "while the station is there, its frequency is not clear");
    for (int i = 0; i < FT8GAP_HISTORY; ++i) slot(&g, i % 2, NULL, 0, NULL, 0, 1);
    found = ft8gap_find(&g, 0, 1480, 1520, gaps, 3);
    check(found == 1 && gaps[0].clear, "two minutes after it has gone, the frequency is clear again");

    // The limits are kept: nothing is suggested outside them, however quiet.
    ft8gap_reset(&g);
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, NULL, 0, NULL, 0, 1);   // an empty band
    found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
    check(found == 1 && gaps[0].clear && gaps[0].tx_hz >= 400 && gaps[0].tx_hz <= 2300,
          "an empty band gives one suggestion, within the limits");

    puts("FT8 gap finder tests passed");
    return 0;
}
