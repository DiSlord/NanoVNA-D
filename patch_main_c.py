# -*- coding: utf-8 -*-
# Adds the band-list sweep to main.c. Run from the repo root:
#   python patch_main_c.py
import io

def rd(p):
    with io.open(p, 'r', encoding='utf-8', newline='') as f: return f.read()
def wr(p, s):
    with io.open(p, 'w', encoding='utf-8', newline='') as f: f.write(s)
def sub(s, old, new, what):
    if old not in s:
        print('SKIP (already applied or text changed): ' + what); return s
    print('patched: ' + what)
    return s.replace(old, new, 1)

p = 'main.c'
s = rd(p)

s = sub(s,
 '#include "nanovna.h"\n',
 '#include "nanovna.h"\n#include "nv_bands.h"\n',
 'main.c: include nv_bands.h')

s = sub(s,
 'static void set_frequencies(freq_t start, freq_t stop, uint16_t points);\n',
 'static void set_frequencies(freq_t start, freq_t stop, uint16_t points);\n'
 'static void set_frequencies_plain(freq_t start, freq_t stop, uint16_t points);\n',
 'main.c: prototype set_frequencies_plain')

# table variant
s = sub(s,
 'static void\nset_frequencies(freq_t start, freq_t stop, uint16_t points)\n{\n  uint32_t i;',
 'static void\nset_frequencies_plain(freq_t start, freq_t stop, uint16_t points)\n{\n  uint32_t i;',
 'main.c: table variant renamed to set_frequencies_plain')

s = sub(s,
 'freq_t getFrequency(uint16_t idx) {return frequencies[idx];}',
 'freq_t getFrequency_plain(uint16_t idx) {return frequencies[idx];}',
 'main.c: table variant getFrequency -> getFrequency_plain')

# real-time variant
s = sub(s,
 'static void\nset_frequencies(freq_t start, freq_t stop, uint16_t points)\n{\n  freq_t span = stop - start;',
 'static void\nset_frequencies_plain(freq_t start, freq_t stop, uint16_t points)\n{\n  freq_t span = stop - start;',
 'main.c: real-time variant renamed to set_frequencies_plain')

s = sub(s,
 'freq_t getFrequency(uint16_t idx) {return _f_start + _f_delta * idx + (_f_points / 2 + _f_error * idx) / _f_points;}\nfreq_t getFrequencyStep(void) {return _f_delta;}\n#endif\n',
 'freq_t getFrequency_plain(uint16_t idx) {return _f_start + _f_delta * idx + (_f_points / 2 + _f_error * idx) / _f_points;}\nfreq_t getFrequencyStep(void) {return _f_delta;}\n#endif\n\n'
 '// Sweep point frequency: from the band list when one is active, plain range otherwise\n'
 'freq_t getFrequency(uint16_t idx) {return band_sweep_frequency(idx);}\n\n'
 '// Keeps the name the rest of this file uses; the band list keeps its own cache\n'
 'static void\nset_frequencies(freq_t start, freq_t stop, uint16_t points)\n{\n  set_frequencies_plain(start, stop, points);\n}\n',
 'main.c: getFrequency dispatcher + set_frequencies wrapper')

s = sub(s,
 'update_frequencies(void)\n{\n  freq_t start = get_sweep_frequency(ST_START);',
 'update_frequencies(void)\n{\n  band_sweep_prepare();   // rebuild band segments if the tick boxes changed\n  freq_t start = get_sweep_frequency(ST_START);',
 'main.c: band_sweep_prepare() in update_frequencies')

wr(p, s)
