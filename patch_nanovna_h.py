# -*- coding: utf-8 -*-
# Adds the band-list hook to nanovna.h. Run from the repo root:
#   python patch_nanovna_h.py
import io, sys, os

def rd(p):
    with io.open(p, 'r', encoding='utf-8', newline='') as f: return f.read()
def wr(p, s):
    with io.open(p, 'w', encoding='utf-8', newline='') as f: f.write(s)

def sub(s, old, new, what):
    if old not in s:
        print('SKIP (already applied or text changed): ' + what); return s
    print('patched: ' + what)
    return s.replace(old, new, 1)

p = 'nanovna.h'
s = rd(p)
s = sub(s,
 'freq_t getFrequency(uint16_t idx);\nfreq_t getFrequencyStep(void);\n',
 'freq_t getFrequency(uint16_t idx);\nfreq_t getFrequencyStep(void);\n'
 '// Continuous-sweep lookup only; getFrequency() wraps it (see nv_bands.c)\n'
 'freq_t getFrequency_plain(uint16_t idx);\n',
 'nanovna.h: getFrequency_plain + nv_bands.h include')
wr(p, s)
