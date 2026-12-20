# -*- coding: utf-8 -*-
import io
def rd(p):
    with io.open(p,'r',encoding='utf-8',newline='') as f: return f.read()
def wr(p,s):
    with io.open(p,'w',encoding='utf-8',newline='') as f: f.write(s)
p='Makefile'
s=rd(p)
old='       main.c common.c si5351.c tlv320aic3204.c dsp.c plot.c ui.c lcd.c data_storage.c hardware.c vna_math.c\n'
new='       main.c common.c si5351.c tlv320aic3204.c dsp.c plot.c ui.c lcd.c data_storage.c hardware.c vna_math.c \\\n       nv_bands.c\n'
if old in s:
    s=s.replace(old,new,1); print('patched: Makefile: nv_bands.c')
else:
    print('SKIP (already applied or text changed): Makefile')
wr(p,s)
