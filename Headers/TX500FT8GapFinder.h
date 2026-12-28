// Finds a clear place to transmit on an FT8 channel, from what has been heard.
//
// A station transmits in every other 15-second slot. Two stations on one audio
// frequency collide only if they use the same slots, so what matters for a
// frequency is what was heard there in the slots this station would transmit in.
// This keeps the last few slots of each kind and looks for a stretch that was
// quiet in all of them, wide enough for a signal (50 Hz) with a little room
// either side.
//
// "Heard" means two things: a decoded signal, whose frequency is known exactly,
// and energy on the waterfall, which also catches signals too weak or too
// overlapped to decode. Slots in which this station was itself transmitting say
// nothing about the band and are left out.
//
// It knows only what this receiver heard. A frequency quiet here can be busy at
// the station being called: this improves the odds and promises nothing.
//
// Plain C, and all of it in this header, so that it is tested by itself
// (tests/FT8GapFinderTests.c) and needs nothing added to any build line.

#ifndef TX500_FT8_GAP_FINDER_H
#define TX500_FT8_GAP_FINDER_H

#include <string.h>

#define FT8GAP_CELL_HZ      10      // the band is examined in steps of this
#define FT8GAP_CELLS        300     // 0 to 3000 Hz
#define FT8GAP_HISTORY      8       // slots remembered: two minutes, four of each kind
#define FT8GAP_SIGNAL_HZ    50      // what an FT8 signal occupies above its frequency
#define FT8GAP_GUARD_HZ     10      // room wanted either side of it
#define FT8GAP_WINDOW_CELLS ((FT8GAP_SIGNAL_HZ + 2 * FT8GAP_GUARD_HZ) / FT8GAP_CELL_HZ)
// A waterfall value above this, averaged over a slot, counts as a signal. The
// app's waterfall draws noise at about 0.012 to 0.02 and the weakest thing it
// treats as a signal at 0.045.
#define FT8GAP_BUSY_LEVEL   0.035f

typedef struct {
    int parity;                              // 0 or 1
    unsigned char busy[FT8GAP_CELLS];
} ft8gap_slot_t;

typedef struct {
    ft8gap_slot_t slots[FT8GAP_HISTORY];     // oldest first
    int count;
    double level_sum[FT8GAP_CELLS];          // the slot now being heard
    int level_rows;
} ft8gap_t;

typedef struct {
    float tx_hz;      // where to set the transmit frequency
    float low_hz;     // the quiet stretch it sits in
    float high_hz;
    int clear;        // 1: quiet in every remembered slot. 0: only the least busy place there is
} ft8gap_gap_t;

static inline void ft8gap_reset(ft8gap_t *g) { memset(g, 0, sizeof(*g)); }

// One row of the waterfall, `count` values covering 0 to `span_hz`.
static inline void ft8gap_add_spectrum(ft8gap_t *g, const float *levels, int count, float span_hz) {
    if (!g || !levels || count <= 0 || span_hz <= 0.0f) return;
    for (int cell = 0; cell < FT8GAP_CELLS; ++cell) {
        int from = (int)((float)(cell * FT8GAP_CELL_HZ) / span_hz * (float)count);
        int to = (int)((float)((cell + 1) * FT8GAP_CELL_HZ) / span_hz * (float)count);
        if (from >= count) break;
        if (to > count) to = count;
        if (to <= from) to = from + 1;
        float peak = 0.0f;
        for (int i = from; i < to && i < count; ++i) if (levels[i] > peak) peak = levels[i];
        g->level_sum[cell] += peak;
    }
    g->level_rows++;
}

static inline ft8gap_slot_t *ft8gap_push_slot(ft8gap_t *g, int parity) {
    if (g->count == FT8GAP_HISTORY) {
        memmove(&g->slots[0], &g->slots[1], sizeof(ft8gap_slot_t) * (FT8GAP_HISTORY - 1));
        g->count--;
    }
    ft8gap_slot_t *slot = &g->slots[g->count++];
    memset(slot, 0, sizeof(*slot));
    slot->parity = parity ? 1 : 0;
    return slot;
}

// The slot that was being heard has ended. `usable` is 0 if this station
// transmitted in it, or its audio was not the band for any other reason.
static inline void ft8gap_close_slot(ft8gap_t *g, int parity, int usable) {
    if (!g) return;
    if (usable && g->level_rows > 0) {
        ft8gap_slot_t *slot = ft8gap_push_slot(g, parity);
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell)
            slot->busy[cell] = (g->level_sum[cell] / (double)g->level_rows) > (double)FT8GAP_BUSY_LEVEL;
    }
    memset(g->level_sum, 0, sizeof(g->level_sum));
    g->level_rows = 0;
}

// The frequencies decoded in the most recent slot of this parity. They arrive
// a second or two after that slot has been closed.
static inline void ft8gap_add_decodes(ft8gap_t *g, int parity, const float *hz, int count) {
    if (!g || !hz || count <= 0) return;
    parity = parity ? 1 : 0;
    ft8gap_slot_t *slot = NULL;
    for (int i = g->count - 1; i >= 0; --i) if (g->slots[i].parity == parity) { slot = &g->slots[i]; break; }
    if (!slot) slot = ft8gap_push_slot(g, parity);
    for (int i = 0; i < count; ++i) {
        int from = (int)((hz[i] - (float)FT8GAP_GUARD_HZ) / (float)FT8GAP_CELL_HZ);
        int to = (int)((hz[i] + (float)(FT8GAP_SIGNAL_HZ + FT8GAP_GUARD_HZ)) / (float)FT8GAP_CELL_HZ);
        if (from < 0) from = 0;
        for (int cell = from; cell <= to && cell < FT8GAP_CELLS; ++cell) slot->busy[cell] = 1;
    }
}

// How many remembered slots count for this parity (0, 1, or -1 for both kinds).
static inline int ft8gap_slots_for(const ft8gap_t *g, int parity) {
    int n = 0;
    for (int i = 0; i < g->count; ++i) if (parity < 0 || g->slots[i].parity == parity) n++;
    return n;
}

// Up to `max_out` places to transmit, best first, with the transmit frequency
// between min_hz and max_hz. Returns how many were found: 0 until enough has
// been heard (two slots of the kind asked for; for "either", two of each).
static inline int ft8gap_find(const ft8gap_t *g, int parity, float min_hz, float max_hz,
                              ft8gap_gap_t *out, int max_out) {
    if (!g || !out || max_out <= 0 || max_hz < min_hz) return 0;
    if (parity >= 0) {
        if (ft8gap_slots_for(g, parity ? 1 : 0) < 2) return 0;
    } else if (ft8gap_slots_for(g, 0) < 2 || ft8gap_slots_for(g, 1) < 2) {
        return 0;
    }

    int cost[FT8GAP_CELLS];
    memset(cost, 0, sizeof(cost));
    for (int i = 0; i < g->count; ++i) {
        if (parity >= 0 && g->slots[i].parity != (parity ? 1 : 0)) continue;
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell) cost[cell] += g->slots[i].busy[cell];
    }

    // The cells a signal and its guard may fall in, for a transmit frequency within the limits.
    int first = (int)((min_hz - (float)FT8GAP_GUARD_HZ) / (float)FT8GAP_CELL_HZ);
    int last = (int)((max_hz + (float)(FT8GAP_SIGNAL_HZ + FT8GAP_GUARD_HZ)) / (float)FT8GAP_CELL_HZ) - 1;
    if (first < 0) first = 0;
    if (last >= FT8GAP_CELLS) last = FT8GAP_CELLS - 1;
    if (last - first + 1 < FT8GAP_WINDOW_CELLS) return 0;

    int found = 0;
    // Quiet stretches, widest first.
    for (int cell = first; cell <= last; ) {
        if (cost[cell] != 0) { cell++; continue; }
        int start = cell;
        while (cell <= last && cost[cell] == 0) cell++;
        int length = cell - start;
        if (length < FT8GAP_WINDOW_CELLS) continue;
        ft8gap_gap_t gap;
        gap.low_hz = (float)(start * FT8GAP_CELL_HZ);
        gap.high_hz = (float)((start + length) * FT8GAP_CELL_HZ);
        gap.tx_hz = gap.low_hz + ((gap.high_hz - gap.low_hz) - (float)FT8GAP_SIGNAL_HZ) / 2.0f;   // centred
        if (gap.tx_hz < min_hz) gap.tx_hz = min_hz;
        if (gap.tx_hz > max_hz) gap.tx_hz = max_hz;
        gap.clear = 1;
        int at = found < max_out ? found : max_out;
        while (at > 0 && (out[at - 1].high_hz - out[at - 1].low_hz) < (gap.high_hz - gap.low_hz)) at--;
        if (at >= max_out) continue;
        int moved = (found < max_out ? found : max_out - 1) - at;
        if (moved > 0) memmove(&out[at + 1], &out[at], sizeof(ft8gap_gap_t) * (size_t)moved);
        out[at] = gap;
        if (found < max_out) found++;
    }
    if (found > 0) return found;

    // Nothing is quiet throughout: offer the least busy place, and say that is what it is.
    int best = -1, best_cost = 0;
    for (int start = first; start + FT8GAP_WINDOW_CELLS - 1 <= last; ++start) {
        int sum = 0;
        for (int k = 0; k < FT8GAP_WINDOW_CELLS; ++k) sum += cost[start + k];
        if (best < 0 || sum < best_cost) { best = start; best_cost = sum; }
    }
    if (best < 0) return 0;
    out[0].low_hz = (float)(best * FT8GAP_CELL_HZ);
    out[0].high_hz = (float)((best + FT8GAP_WINDOW_CELLS) * FT8GAP_CELL_HZ);
    out[0].tx_hz = out[0].low_hz + (float)FT8GAP_GUARD_HZ;
    if (out[0].tx_hz < min_hz) out[0].tx_hz = min_hz;
    if (out[0].tx_hz > max_hz) out[0].tx_hz = max_hz;
    out[0].clear = 0;
    return 1;
}

#endif
