// Finds a clear place to transmit on an FT8 channel, from what has been heard.
//
// A station transmits in every other 15-second slot. Two stations on one audio
// frequency collide only if they use the same slots, so what matters for a
// frequency is what was heard there in the slots this station would transmit in.
// This keeps the last few slots of each kind and looks for a stretch that was
// quiet in the most recent of them, wide enough for a signal (50 Hz) with a little
// room either side.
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
// A stretch of the waterfall counts as holding a signal when its level, averaged
// over its width and over the slot, is above a threshold set for that slot: the
// level that the quietest third of the passband (400 to 2400 Hz) stays under, but
// never below FT8GAP_BUSY_LEVEL nor above FT8GAP_BUSY_CEILING. So on an empty band
// nothing counts as a signal, on a full one the quietest third still counts as
// quiet, which is what an operator means by "the emptiest places", and on a band
// of strong signals wall to wall nothing does. A decoded station is busy whatever
// its level. The
// app's waterfall draws the noise floor near zero, a noisy band's speckle at
// perhaps 0.03 to 0.06 on average, and visible signals from about 0.15 up.
// (The first version took the strongest point in each stretch, not the
// average, with a lower level: on a noisy 40 m band every stretch then counted
// as busy, and nothing was ever offered as clear.)
// (And then the level was fixed at 0.09: in the fuller kind of slot on that band the
// background between stations sat at 0.10 to 0.13, and again everything was busy.)
#define FT8GAP_BUSY_LEVEL   0.09f
#define FT8GAP_BUSY_CEILING 0.16f

typedef struct {
    int parity;                              // 0 or 1
    unsigned char busy[FT8GAP_CELLS];
    float level[FT8GAP_CELLS];               // how loud each stretch was, from the waterfall
    float threshold;                         // the level that counted as a signal in this slot
} ft8gap_slot_t;

typedef struct {
    ft8gap_slot_t slots[FT8GAP_HISTORY];     // oldest first
    int count;
    double level_sum[FT8GAP_CELLS];          // the slot now being heard
    int level_rows;
    // Of the last slot closed, for checking the levels above against a real band:
    float last_quiet, last_median, last_loud, last_threshold;   // quietest tenth, middle, loudest tenth
    int last_busy_cells;
} ft8gap_t;

typedef struct {
    float tx_hz;      // where to set the transmit frequency
    float low_hz;     // the quiet stretch it sits in
    float high_hz;
    int clear;        // 1: nothing heard there in the last two slots of each kind. 0: only the least busy place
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
        double sum = 0.0;
        for (int i = from; i < to; ++i) sum += levels[i];
        g->level_sum[cell] += sum / (double)(to - from);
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
        // The levels across the passband, in order, to find this slot's quiet level.
        enum { FIRST = 400 / FT8GAP_CELL_HZ, LAST = 2400 / FT8GAP_CELL_HZ, N = LAST - FIRST };
        float sorted[N];
        for (int i = 0; i < N; ++i) {
            float v = (float)(g->level_sum[FIRST + i] / (double)g->level_rows);
            int at = i;
            while (at > 0 && sorted[at - 1] > v) { sorted[at] = sorted[at - 1]; at--; }
            sorted[at] = v;
        }
        float threshold = sorted[N * 35 / 100];
        if (threshold < FT8GAP_BUSY_LEVEL) threshold = FT8GAP_BUSY_LEVEL;
        if (threshold > FT8GAP_BUSY_CEILING) threshold = FT8GAP_BUSY_CEILING;
        ft8gap_slot_t *slot = ft8gap_push_slot(g, parity);
        slot->threshold = threshold;
        int busy = 0;
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell) {
            slot->level[cell] = (float)(g->level_sum[cell] / (double)g->level_rows);
            slot->busy[cell] = slot->level[cell] > threshold;
            busy += slot->busy[cell];
        }
        g->last_quiet = sorted[N / 10];
        g->last_median = sorted[N / 2];
        g->last_loud = sorted[N - 1 - N / 10];
        g->last_threshold = threshold;
        g->last_busy_cells = busy;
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

// How full the band was in the two most recent slots of one kind: busy cells, on average.
static inline int ft8gap_busy_cells(const ft8gap_t *g, int parity) {
    int slots = 0, busy = 0;
    for (int i = g->count - 1; i >= 0 && slots < 2; --i) {
        if (g->slots[i].parity != (parity ? 1 : 0)) continue;
        slots++;
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell) busy += g->slots[i].busy[cell];
    }
    return slots ? busy / slots : 0;
}

// How occupied the band has been in the two most recent slots of one kind, for drawing:
// FT8GAP_CELLS values, one for each 10 Hz, on the waterfall's scale. Where a station was
// decoded the value is raised to at least the level that counts as a signal, so that a
// station too weak to show on the waterfall still shows here. `threshold` receives that
// level. Returns the number of slots it is drawn from: 0 if there is nothing to draw.
static inline int ft8gap_profile(const ft8gap_t *g, int parity, float *out, float *threshold) {
    if (!g || !out) return 0;
    int slots = 0;
    float level = 0.0f;
    memset(out, 0, sizeof(float) * FT8GAP_CELLS);
    for (int i = g->count - 1; i >= 0 && slots < 2; --i) {
        const ft8gap_slot_t *slot = &g->slots[i];
        if (slot->parity != (parity ? 1 : 0)) continue;
        float floor_for_busy = slot->threshold > 0.0f ? slot->threshold : FT8GAP_BUSY_LEVEL;
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell) {
            float v = slot->level[cell];
            if (slot->busy[cell] && v < floor_for_busy * 1.25f) v = floor_for_busy * 1.25f;
            out[cell] += v;
        }
        level += floor_for_busy;
        slots++;
    }
    if (slots == 0) return 0;
    for (int cell = 0; cell < FT8GAP_CELLS; ++cell) out[cell] /= (float)slots;
    if (threshold) *threshold = level / (float)slots;
    return slots;
}

// Up to `max_out` places to transmit, best first, with the transmit frequency
// between min_hz and max_hz (at most eight). Returns how many were found: 0 until
// enough has been heard (two slots of the kind asked for; for "either", two of each).
static inline int ft8gap_find(const ft8gap_t *g, int parity, float min_hz, float max_hz,
                              ft8gap_gap_t *out, int max_out) {
    if (!g || !out || max_out <= 0 || max_hz < min_hz) return 0;
    if (parity >= 0) {
        if (ft8gap_slots_for(g, parity ? 1 : 0) < 2) return 0;
    } else if (ft8gap_slots_for(g, 0) < 2 || ft8gap_slots_for(g, 1) < 2) {
        return 0;
    }

    // What counts is the band as it is now. A contact lasts a minute or so, and a place
    // that was busy two minutes ago and has been empty since is free. So a place is
    // "clear" if nothing was heard there in the two most recent slots of each kind asked
    // for, which is also what the waterfall on the screen shows. The slots before those
    // are used only to choose between clear places: one that was already quiet then is
    // preferred to one a station has just left.
    // (At first a place had to be quiet in all eight remembered slots. On a full 40 m band
    // in the evening no place was, and nothing was ever offered as clear.)
    int cost[FT8GAP_CELLS], older[FT8GAP_CELLS];
    float loudness[FT8GAP_CELLS];
    memset(cost, 0, sizeof(cost));
    memset(older, 0, sizeof(older));
    memset(loudness, 0, sizeof(loudness));
    int seen[2] = {0, 0}, recent = 0;
    for (int i = g->count - 1; i >= 0; --i) {
        int kind = g->slots[i].parity;
        if (parity >= 0 && kind != (parity ? 1 : 0)) continue;
        int is_recent = seen[kind]++ < 2;
        int *into = is_recent ? cost : older;
        recent += is_recent;
        for (int cell = 0; cell < FT8GAP_CELLS; ++cell) {
            into[cell] += g->slots[i].busy[cell];
            if (is_recent) loudness[cell] += g->slots[i].level[cell];
        }
    }
    if (recent > 0) for (int cell = 0; cell < FT8GAP_CELLS; ++cell) loudness[cell] /= (float)recent;

    // The cells a signal and its guard may fall in, for a transmit frequency within the limits.
    int first = (int)((min_hz - (float)FT8GAP_GUARD_HZ) / (float)FT8GAP_CELL_HZ);
    int last = (int)((max_hz + (float)(FT8GAP_SIGNAL_HZ + FT8GAP_GUARD_HZ)) / (float)FT8GAP_CELL_HZ) - 1;
    if (first < 0) first = 0;
    if (last >= FT8GAP_CELLS) last = FT8GAP_CELLS - 1;
    if (last - first + 1 < FT8GAP_WINDOW_CELLS) return 0;

    // Every place a signal and its guard would fit with nothing heard recently, scored:
    // the quieter the waterfall there the better; then a place that was quiet earlier too;
    // then one further from its neighbours. The best is taken, then the best of what does
    // not overlap it, and so on.
    float score[FT8GAP_CELLS];
    int run_start[FT8GAP_CELLS], run_end[FT8GAP_CELLS];
    for (int cell = 0; cell < FT8GAP_CELLS; ++cell) score[cell] = -1.0f;
    for (int cell = first; cell <= last; ) {
        if (cost[cell] != 0) { cell++; continue; }
        int start = cell;
        while (cell <= last && cost[cell] == 0) cell++;
        int end = cell;   // one past the stretch
        for (int at = start; at + FT8GAP_WINDOW_CELLS <= end; ++at) {
            float level = 0.0f; int used = 0;
            for (int k = 0; k < FT8GAP_WINDOW_CELLS; ++k) { level += loudness[at + k]; used += older[at + k]; }
            int room = at - start < end - (at + FT8GAP_WINDOW_CELLS) ? at - start : end - (at + FT8GAP_WINDOW_CELLS);
            if (room > 5) room = 5;
            score[at] = level / (float)FT8GAP_WINDOW_CELLS + 0.02f * (float)used - 0.0005f * (float)room;
            if (score[at] < 0.0f) score[at] = 0.0f;
            run_start[at] = start;
            run_end[at] = end;
        }
    }
    int found = 0;
    if (max_out > 8) max_out = 8;
    int taken[8];
    while (found < max_out) {
        int best = -1;
        for (int at = first; at + FT8GAP_WINDOW_CELLS - 1 <= last; ++at) {
            if (score[at] < 0.0f) continue;
            int overlaps = 0;
            for (int t = 0; t < found; ++t)
                if (at < taken[t] + FT8GAP_WINDOW_CELLS && taken[t] < at + FT8GAP_WINDOW_CELLS) overlaps = 1;
            if (!overlaps && (best < 0 || score[at] < score[best])) best = at;
        }
        if (best < 0) break;
        taken[found] = best;
        out[found].low_hz = (float)(run_start[best] * FT8GAP_CELL_HZ);
        out[found].high_hz = (float)(run_end[best] * FT8GAP_CELL_HZ);
        out[found].tx_hz = (float)(best * FT8GAP_CELL_HZ + FT8GAP_GUARD_HZ);
        if (out[found].tx_hz < min_hz) out[found].tx_hz = min_hz;
        if (out[found].tx_hz > max_hz) out[found].tx_hz = max_hz;
        out[found].clear = 1;
        found++;
    }
    if (found > 0) return found;

    for (int cell = 0; cell < FT8GAP_CELLS; ++cell) cost[cell] = 4 * cost[cell] + older[cell];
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
