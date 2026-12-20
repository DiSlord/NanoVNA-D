# -*- coding: utf-8 -*-
# Apply every part of the band-list patch to a NanoVNA-D checkout.
#   python patch_all.py [path-to-NanoVNA-D]
# Copies nv_bands.c / nv_bands.h in, then patches main.c, nanovna.h, ui.c, Makefile.
import os, shutil, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
root = sys.argv[1] if len(sys.argv) > 1 else '.'
if not os.path.isfile(os.path.join(root, 'main.c')):
    sys.exit('no main.c in %s - pass the NanoVNA-D folder' % root)

for f in ('nv_bands.c', 'nv_bands.h'):
    shutil.copyfile(os.path.join(here, f), os.path.join(root, f))
    print('copied: ' + f)

os.chdir(root)
for script in ('patch_nanovna_h.py', 'patch_main_c.py', 'patch_ui_c.py', 'patch_Makefile.py'):
    print('--- ' + script)
    subprocess.check_call([sys.executable, os.path.join(here, script)])
print('done')
