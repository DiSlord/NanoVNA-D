/*
 * nv_bands.c - band list (multi-segment sweep) support for NanoVNA-D
 * See nv_bands.h for what this does and INTEGRATION.md for how to wire it in.
 *
 * GPLv3, same as the rest of the NanoVNA-D project.
 */
#include <string.h>
#include "nanovna.h"
#include "nv_bands.h"

// Sweep points for the current band list, rebuilt on demand
static void band_sweep_rebuild(void);

/*
 * Band tables. Add a table and a menu for another country / region -
 * nothing else in the firmware knows these numbers.
 * Frequencies are Hz. UK table = IARU Region 1 band plan, general-use
 * segments (the bits most UK licences can use without special permission).
 */
const band_def_t uk_ham_bands[] = {
  {"160m",   1810000,   2000000},
  {"80m",    3500000,   3800000},
  {"60m",    5258500,   5406500},
  {"40m",    7000000,   7200000},
  {"30m",   10100000,  10150000},
  {"20m",   14000000,  14350000},
  {"17m",   18068000,  18168000},
  {"15m",   21000000,  21450000},
  {"12m",   24890000,  24990000},
  {"10m",   28000000,  29700000},
  {"6m",    50000000,  52000000},
  {"4m",    70000000,  70500000},
  {"2m",   144000000, 146000000},
  {"70cm", 430000000, 440000000},
};
const uint8_t uk_ham_band_count = sizeof(uk_ham_bands) / sizeof(uk_ham_bands[0]);

// List pool: one list per stored preset. Slots are handed out by band_list_new().
band_list_t band_lists[BAND_LIST_SLOTS];

// Scratch memory for segments and frequencies (RAM, ~130 bytes)
static band_seg_t  band_segs[BAND_LIST_MAX];
static band_freq_t band_freqs[SWEEP_POINTS_MAX];
static uint16_t    band_seg_count  = 0;
static uint16_t    band_sweep_pts  = 0;
static uint8_t     band_mode       = 0;   // 0 = plain sweep, 1 = band list sweep
static uint8_t     band_stale      = 0;   // 1 = selection changed, rebuild before next sweep

// Slot used by the UI when it has no better idea (one shared list)
static uint16_t band_list_active = 0;

int band_list_new(const band_def_t *bands, uint8_t count, uint16_t mask) {
  for (int i = 0; i < BAND_LIST_SLOTS; i++) {
    if (band_lists[i].bands == NULL) {
      band_lists[i].bands = bands;
      band_lists[i].count = count;
      band_lists[i].mask  = mask;
      return i;
    }
  }
  return -1;
}

uint8_t band_list_get_mask_is_set(uint16_t list, uint8_t band) {
  if (list >= BAND_LIST_SLOTS) return 0;
  return (band_lists[list].mask >> band) & 1;
}

uint16_t band_list_toggle(uint16_t list, uint8_t band) {
  if (list >= BAND_LIST_SLOTS || band >= band_lists[list].count)
    return list < BAND_LIST_SLOTS ? band_lists[list].mask : 0;
  band_lists[list].mask ^= (1 << band);
  return band_lists[list].mask;
}

/*
 * Build the segment table from the ticked bands.
 * Ticked bands are taken in frequency order; neighbours that touch or overlap
 * become one segment, so 40m + 20m gives two pieces and 6m + 4m one piece.
 */
uint16_t band_list_segments(const band_list_t *bl, band_seg_t *segs, uint16_t max_segs) {
  uint16_t n = 0;
  if (bl == NULL || bl->bands == NULL || bl->mask == 0 || max_segs == 0)
    return 0;
  for (uint8_t i = 0; i < bl->count && n < max_segs; i++) {
    if (((bl->mask >> i) & 1) == 0) continue;
    band_freq_t f0 = bl->bands[i].f0;
    band_freq_t f1 = bl->bands[i].f1;
    if (f0 < FREQUENCY_MIN) f0 = FREQUENCY_MIN;
    if (f1 > FREQUENCY_MAX) f1 = FREQUENCY_MAX;
    if (f1 < f0) continue;
    // merge into the previous segment when they touch or overlap
    if (n > 0 && f0 <= segs[n-1].f1) {
      if (f1 > segs[n-1].f1) segs[n-1].f1 = f1;
      continue;
    }
    segs[n].f0 = f0;
    segs[n].f1 = f1;
    segs[n].t  = i + 1;
    n++;
  }
  return n;
}

/*
 * Spread `points` over the segments. Each segment gets a share proportional to
 * its frequency span (this keeps the x axis linear in frequency, as on a normal
 * sweep), but never less than 2 points, so a narrow band is still visible.
 * A segment that cannot be given a single point is dropped.
 */
uint16_t band_segments_points(const band_seg_t *segs, uint16_t count,
                              band_freq_t *freqs, uint16_t points) {
  if (count == 0 || points < 2) return 0;
  uint64_t total_span = 0;
  uint16_t used = 0;
  for (uint16_t i = 0; i < count; i++) {
    uint64_t span = (uint64_t)segs[i].f1 - segs[i].f0;
    total_span += span ? span : 1;
    used += 2;                                  // reserve a start and a stop point
  }
  if (used > points) used = points;             // very many segments, keep what fits

  uint16_t left = points - used;                // points to share by span
  uint16_t idx  = 0;
  for (uint16_t i = 0; i < count && idx < points; i++) {
    uint64_t span = (uint64_t)segs[i].f1 - segs[i].f0;
    if (span == 0) span = 1;
    uint16_t seg_pts = 2;
    if (total_span) seg_pts += (uint16_t)((uint64_t)left * span / total_span);
    if (seg_pts > points - idx) seg_pts = points - idx;
    if (seg_pts < 2) {                          // out of points, drop the rest
      break;
    }
    band_freq_t step = (segs[i].f1 - segs[i].f0) / (seg_pts - 1);
    if (step == 0) step = 1;
    band_freq_t f = segs[i].f0;
    for (uint16_t j = 0; j < seg_pts && idx < points; j++, idx++, f += step)
      freqs[idx] = f;
    // last point of the segment sits exactly on the band edge
    freqs[idx - 1] = segs[i].f1;
  }
  return idx;
}

/* Rebuild the current sweep from the active list. Called when the tick boxes,
 * the list, or the point count change. */
static void band_sweep_rebuild(void) {
  band_seg_count = band_list_segments(&band_lists[band_list_active], band_segs, BAND_LIST_MAX);
  if (band_seg_count == 0) {                    // nothing ticked: fall back to a plain sweep
    band_mode = 0;
    band_sweep_pts = sweep_points;
    return;
  }
  band_sweep_pts = band_segments_points(band_segs, band_seg_count, band_freqs, sweep_points);
  if (band_sweep_pts < 2) {                     // could not place the segments
    band_mode = 0;
    band_sweep_pts = sweep_points;
  } else {
    band_mode = 1;
  }
}

/*
 * These three are the hooks the rest of the firmware calls.
 */
band_freq_t band_sweep_frequency(uint16_t idx) {
  if (band_mode && idx < band_sweep_pts)
    return band_freqs[idx];
  return getFrequency_plain(idx);               // continuous sweep, as before
}

uint16_t band_sweep_points(void) {
  return band_mode ? band_sweep_pts : sweep_points;
}

uint8_t band_mode_is_on(void) {
  return band_mode;
}

void band_mode_set_on(uint8_t on) {
  if (on) {
    band_stale = 1;
  } else {
    band_mode  = 0;
    band_stale = 0;
  }
}

/* Call after any tick change: the next sweep picks the new list up. */
void band_list_changed(void) {
  band_stale = 1;
}

/*
 * Called by update_frequencies() (main.c) right before it sets the sweep up.
 * Keeps the frequency cache in step with the current list.
 */
void band_sweep_prepare(void) {
  if (band_stale) {                             // list switched on, or tick boxes changed
    band_stale = 0;
    band_sweep_rebuild();
  } else if (band_mode && band_sweep_pts != sweep_points) { // point count changed under us
    band_sweep_rebuild();
  }
}
