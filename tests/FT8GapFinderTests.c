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
    check(found == 3, "places are found in a busy band");
    check(gaps[0].clear && inside(&gaps[0], 1000, 1200) && gaps[0].tx_hz >= 1040 && gaps[0].tx_hz <= 1110,
          "the first is in the widest quiet stretch, away from its edges");
    int narrow = 0;
    for (int i = 0; i < found; ++i) {
        check(gaps[i].clear && (inside(&gaps[i], 1000, 1200) || inside(&gaps[i], 1700, 1800)), "every place offered is in a quiet stretch");
        narrow += inside(&gaps[i], 1700, 1800);
        for (int j = 0; j < i; ++j)
            check(gaps[i].tx_hz >= gaps[j].tx_hz + 70 || gaps[j].tx_hz >= gaps[i].tx_hz + 70, "and no two of them overlap");
    }
    check(narrow == 1, "the narrower stretch is offered too");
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
    check(found == 3 && inside(&gaps[0], 1000, 1200), "and the advice is unchanged by it");

    // Old slots are forgotten: a station that has gone stops blocking its frequency.
    ft8gap_reset(&g);
    float one[] = {1500.0f};
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, one, 1, NULL, 0, 1);
    found = ft8gap_find(&g, 0, 1480, 1520, gaps, 3);
    check(found == 1 && !gaps[0].clear, "while the station is there, its frequency is not clear");
    for (int i = 0; i < FT8GAP_HISTORY; ++i) slot(&g, i % 2, NULL, 0, NULL, 0, 1);
    found = ft8gap_find(&g, 0, 1480, 1520, gaps, 3);
    check(found == 1 && gaps[0].clear, "two minutes after it has gone, the frequency is clear again");

    // A noisy band: speckle everywhere, averaging 0.06 with points up to 0.25, and signals
    // standing above it. The noise must not count as signals (as it did at first, when a
    // 40 m band in the evening showed no clear place at all), and the signals still must.
    ft8gap_reset(&g);
    {
        static float levels[BINS];
        unsigned int seed = 12345u;
        float stations[] = {500, 700, 900, 1300, 1500, 1900, 2100};
        for (int s = 0; s < 4; ++s) {
            for (int r = 0; r < 140; ++r) {
                for (int i = 0; i < BINS; ++i) {
                    seed = seed * 1664525u + 1013904223u;
                    float u = (float)(seed >> 8) / 16777216.0f;
                    levels[i] = u < 0.85f ? 0.03f + 0.02f * u : 0.25f * u;   // mostly low, some bright points
                }
                for (int k = 0; k < 7; ++k)
                    for (int i = (int)(stations[k] / SPAN * BINS); i <= (int)((stations[k] + 50.0f) / SPAN * BINS); ++i)
                        levels[i] = 0.35f;
                ft8gap_add_spectrum(&g, levels, BINS, SPAN);
            }
            ft8gap_close_slot(&g, s % 2, 1);
        }
        found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
        check(found == 3 && gaps[0].clear && gaps[1].clear && gaps[2].clear, "a noisy band still has clear places between its signals");
        for (int i = 0; i < found; ++i)
            for (int k = 0; k < 7; ++k)
                check(gaps[i].tx_hz + 50.0f <= stations[k] || gaps[i].tx_hz >= stations[k] + 50.0f,
                      "and none of them is on a station");
        check(g.last_quiet > 0.02f && g.last_quiet < 0.09f && g.last_loud > 0.2f, "the levels of the last slot are kept for inspection");
    }

    // A place a station has just left is clear, but one that was already quiet is preferred.
    ft8gap_reset(&g);
    {
        float walls[60]; int w = 0;        // busy everywhere but 900 to 1000 and 1600 to 1700
        float plus[60]; int q = 0;         // the same, with a station at 925 as well
        for (float f = 300; f <= 2450; f += 50) {
            if ((f >= 900 && f < 1000) || (f >= 1600 && f < 1700)) continue;
            walls[w++] = f; plus[q++] = f;
        }
        plus[q++] = 925.0f;
        for (int i = 0; i < 4; ++i) slot(&g, i % 2, plus, q, NULL, 0, 1);     // older: the station is there
        found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
        check(found == 1 && inside(&gaps[0], 1600, 1700), "while the station is there, only the other place is clear");
        for (int i = 0; i < 4; ++i) slot(&g, i % 2, walls, w, NULL, 0, 1);    // recent: it has gone
        found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
        check(found == 2 && gaps[0].clear && gaps[1].clear, "a minute after it has gone, its place is clear too");
        check(inside(&gaps[0], 1600, 1700) && inside(&gaps[1], 900, 1000), "but the place that was quiet all along comes first");
    }

    // A full band: every place used at some time in two minutes, but not all at once.
    // Something is clear now, and it is offered.
    ft8gap_reset(&g);
    {
        float early[60]; int e = 0; float late[60]; int l = 0;
        for (float f = 300; f <= 2450; f += 50) { if (f < 1200 || f >= 1300) early[e++] = f; }
        for (float f = 300; f <= 2450; f += 50) { if (f < 1800 || f >= 1900) late[l++] = f; }
        for (int i = 0; i < 4; ++i) slot(&g, i % 2, early, e, NULL, 0, 1);
        for (int i = 0; i < 4; ++i) slot(&g, i % 2, late, l, NULL, 0, 1);
        found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
        check(found == 1 && gaps[0].clear && inside(&gaps[0], 1800, 1900), "on a full band, the place that is clear now is found");
        check(ft8gap_busy_cells(&g, 0) > 150 && ft8gap_busy_cells(&g, 1) > 150, "and the band is reported as full");
    }

    // A full band as it was measured on 40 m: between the stations the background sits at
    // 0.12, above the fixed level that first counted as a signal, and the empty places are
    // only a little quieter, at 0.07. Those are the places to find, in that kind of slot.
    ft8gap_reset(&g);
    {
        static float levels[BINS];
        for (int s = 0; s < 4; ++s) {
            for (int i = 0; i < BINS; ++i) {
                float hz = (float)i * SPAN / BINS;
                float v = (hz < 300 || hz > 2700) ? 0.02f : 0.12f;                 // the radio's filter, then the band
                if ((hz >= 600 && hz < 700) || (hz >= 1850 && hz < 2000)) v = 0.07f;   // two empty places
                if ((hz >= 900 && hz < 950) || (hz >= 1400 && hz < 1450)) v = 0.35f;   // two strong stations
                levels[i] = v;
            }
            for (int r = 0; r < 140; ++r) ft8gap_add_spectrum(&g, levels, BINS, SPAN);
            ft8gap_close_slot(&g, s % 2, 1);
        }
        found = ft8gap_find(&g, 0, 400, 2300, gaps, 3);
        check(found == 3, "on a band with a raised background, places are still offered");
        check((inside(&gaps[0], 600, 700) && inside(&gaps[1], 1850, 2000)) ||
              (inside(&gaps[0], 1850, 2000) && inside(&gaps[1], 600, 700)),
              "and the two emptiest places come before anywhere else");
        check(gaps[2].tx_hz + 50 <= 900 || gaps[2].tx_hz >= 950, "and nothing offered is on a station");
        check(g.last_threshold >= 0.09f && g.last_threshold <= 0.16f, "with the level for a signal set from the band itself");
    }

    // The curve drawn for each kind of slot.
    ft8gap_reset(&g);
    {
        float curve[FT8GAP_CELLS]; float level = 0.0f;
        check(ft8gap_profile(&g, 0, curve, &level) == 0, "no curve before anything is heard");
        float strong[] = {1500.0f}, weak_station[] = {800.0f};
        slot(&g, 0, strong, 1, weak_station, 1, 1);     // even: a strong signal at 1500, a decode at 800 with no energy
        slot(&g, 1, NULL, 0, NULL, 0, 1);               // odd: nothing
        check(ft8gap_profile(&g, 0, curve, &level) == 1 && level >= 0.09f, "a curve for the even slots, with its signal level");
        check(curve[152] > 0.3f, "a strong signal stands high on it");
        check(curve[82] >= level && curve[82] < 0.3f, "a station decoded but not seen on the waterfall still shows as a bump");
        check(curve[120] < level && curve[200] < level, "and the empty places stay under the signal level");
        check(ft8gap_profile(&g, 1, curve, &level) == 1 && curve[152] < level && curve[82] < level,
              "the odd slots have their own curve, with neither station on it");
    }

    // The limits are kept: nothing is suggested outside them, however quiet.
    ft8gap_reset(&g);
    for (int i = 0; i < 4; ++i) slot(&g, i % 2, NULL, 0, NULL, 0, 1);   // an empty band
    found = ft8gap_find(&g, -1, 400, 2300, gaps, 3);
    check(found == 3, "an empty band gives as many suggestions as were asked for");
    for (int i = 0; i < found; ++i)
        check(gaps[i].clear && gaps[i].tx_hz >= 400 && gaps[i].tx_hz <= 2300, "all of them within the limits");

    puts("FT8 gap finder tests passed");
    return 0;
}
