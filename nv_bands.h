/*
 * nv_bands.h - band list (multi-segment sweep) support for NanoVNA-D
 *
 * Allows the sweep to be built from several independent frequency segments,
 * each defined by a start/stop pair, instead of one continuous range.
 * Typical use: tick a few amateur bands in STIMULUS -> BANDS and see only
 * those slices of the spectrum on any display type (Smith, SWR, logmag...).
 *
 * Part of the NanoVNA-D source tree. GPLv3, same as the rest of the project.
 *
 * Integration:
 *   1. copy this file into the project root (beside nanovna.h)
 *   2. add the #include, the prototypes and the getFrequency() change shown
 *      in INTEGRATION.md to nanovna.h / main.c
 *   3. add the STIMULUS -> BANDS submenu (ui.c snippet in INTEGRATION.md)
 */
#pragma once

#include <stdint.h>

typedef uint32_t band_freq_t;   // same width as freq_t (32 bit)

// Maximum number of entries in a list (bands + gaps for one continuous range)
#define BAND_LIST_MAX       12
// Size of the list memory pool (one list per stored preset; reduce if tight on RAM)
#define BAND_LIST_SLOTS      2

// One entry = one continuous piece of spectrum. t == 0 marks the end of list.
typedef struct {
  band_freq_t f0;               // segment start frequency, Hz
  band_freq_t f1;               // segment stop frequency, Hz (f1 >= f0)
  uint8_t     t;                // id of the source band (0 = plain range, 1..N = band table index + 1)
  uint8_t     reserved;
  uint16_t    points;           // sweep points given to this segment (band_segments_points)
} band_seg_t;

// One selectable band (a band plan line)
typedef struct {
  const char *name;             // short label shown on the menu button, e.g. "80m"
  band_freq_t f0;               // band start, Hz
  band_freq_t f1;               // band end, Hz
} band_def_t;

// A band list: table of bands + selection mask
typedef struct {
  const band_def_t *bands;      // band table (in flash)
  uint8_t           count;      // entries in the band table
  uint16_t          mask;       // bit n set = band n ticked (16 bands max)
} band_list_t;

extern const band_def_t uk_ham_bands[];   // band plan table
extern const uint8_t    uk_ham_band_count;
extern band_list_t      band_lists[BAND_LIST_SLOTS];

// Build a list into a pool slot; returns slot index, -1 if no free slot
int  band_list_new(const band_def_t *bands, uint8_t count, uint16_t mask);

// Ticked bands -> segments. Plain range (0 .. SWEEP_POINTS_MAX - 1) is used for
// bands that are not adjacent, adjacent ticked bands are merged into one piece.
// Returns segment count (0 if nothing ticked).
uint16_t band_list_segments(const band_list_t *bl, band_seg_t *segs, uint16_t max_segs);

// Segments -> sweep points, returns the number of points written (may be less
// than points when some segments are too short to get a point).
uint16_t band_segments_points(band_seg_t *segs, uint16_t count,
                              band_freq_t *freqs, uint16_t points);

// Frequency of point idx in the current sweep (band list aware, continuous when off)
band_freq_t band_sweep_frequency(uint16_t idx);

// Rebuild the band list sweep if the selection changed; called from update_frequencies()
void band_sweep_prepare(void);

// Called after any tick change, the next sweep picks the new list up
void band_list_changed(void);
// 1 while a tick / on-off change is waiting for the main loop to apply it
uint8_t band_plan_changed(void);

// Pick the list slot the sweep is built from (the UI edits this one)
void band_list_select(uint16_t slot);

// Sweep point count for the current sweep (nominal points minus short-segment losses)
uint16_t band_sweep_points(void);

// Segments of the current sweep (0 when the band list is off)
uint16_t band_sweep_segment_count(void);
// Index of the last point of segment `seg` (0 when off / out of range).
// A point index >= this value starts a new band: no line is drawn from the
// point before it, the two are not neighbours in frequency.
uint16_t band_sweep_segment_end(uint16_t seg);

// Is the band list mode active? 0 = off, 1 = on
uint8_t band_mode_is_on(void);
void    band_mode_set_on(uint8_t on);

// Tick/untick band n in list slot `list`; returns new mask
uint16_t band_list_toggle(uint16_t list, uint8_t band);
uint8_t  band_list_get_mask_is_set(uint16_t list, uint8_t band);
