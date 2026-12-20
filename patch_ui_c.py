# -*- coding: utf-8 -*-
# Adds STIMULUS -> BANDS to ui.c. Run from the repo root:
#   python patch_ui_c.py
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

CALLBACKS = r'''
/*
 * Band list (STIMULUS -> BANDS)
 * One tick box per entry of the band table in nv_bands.c, so the sweep can be
 * built from several separate bands instead of one continuous range.
 */
const menuitem_t menu_bands[];
static uint16_t band_menu_list = 0;              // pool slot this menu edits

static void band_menu_init(void) {
  if (band_lists[band_menu_list].bands == NULL)
    band_menu_list = band_list_new(uk_ham_bands, uk_ham_band_count, 0);
  if (band_menu_list >= BAND_LIST_SLOTS) band_menu_list = 0;
}

static void band_menu_apply(void) {
  band_list_changed();
  request_to_redraw(REDRAW_AREA | REDRAW_FREQUENCY | REDRAW_CAL_STATUS);
}

static UI_FUNCTION_ADV_CALLBACK(menu_bands_sel_acb) {
  (void)data;
  if (b) {
    b->p1.text = band_mode_is_on() ? "ON" : "OFF";
    return;
  }
  band_menu_init();
  menu_push_submenu(menu_bands);
}

// One band: draws its name and a tick, toggles it when pressed
static UI_FUNCTION_ADV_CALLBACK(menu_band_acb) {
  band_menu_init();
  const band_def_t *bd = &band_lists[band_menu_list].bands[data];
  if (b) {
    b->icon = band_list_get_mask_is_set(band_menu_list, data) ? BUTTON_ICON_CHECK
                                                             : BUTTON_ICON_NOCHECK;
    b->p1.text = bd->name;
    return;
  }
  band_list_toggle(band_menu_list, data);
  band_mode_set_on(band_lists[band_menu_list].mask != 0);
  band_menu_apply();
}

// data: 0 = NONE, 1 = ALL
static UI_FUNCTION_CALLBACK(menu_band_apply_cb) {
  band_menu_init();
  if (data)
    band_lists[band_menu_list].mask = (1 << uk_ham_band_count) - 1;
  else
    band_lists[band_menu_list].mask = 0;
  band_mode_set_on(band_lists[band_menu_list].mask != 0);
  band_menu_apply();
}

'''

MENU = r'''// One row per band of uk_ham_bands[] (14), then ALL / NONE. MENU_BUTTON_MAX is 16.
const menuitem_t menu_bands[] = {
  { MT_ADV_CALLBACK,  0, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  1, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  2, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  3, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  4, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  5, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  6, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  7, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  8, NULL, menu_band_acb },
  { MT_ADV_CALLBACK,  9, NULL, menu_band_acb },
  { MT_ADV_CALLBACK, 10, NULL, menu_band_acb },
  { MT_ADV_CALLBACK, 11, NULL, menu_band_acb },
  { MT_ADV_CALLBACK, 12, NULL, menu_band_acb },
  { MT_ADV_CALLBACK, 13, NULL, menu_band_acb },
  { MT_CALLBACK,      1, "ALL",  menu_band_apply_cb },
  { MT_CALLBACK,      0, "NONE", menu_band_apply_cb },
  { MT_NEXT, 0, NULL, menu_back } // next-> menu_back
};

'''

p = 'ui.c'
s = rd(p)

s = sub(s,
 '#include "nanovna.h"\n',
 '#include "nanovna.h"\n#include "nv_bands.h"\n',
 'ui.c: include nv_bands.h')

s = sub(s,
 'static const uint16_t point_counts_set[POINTS_SET_COUNT] = POINTS_SET;\n',
 CALLBACKS + 'static const uint16_t point_counts_set[POINTS_SET_COUNT] = POINTS_SET;\n',
 'ui.c: band callbacks')

s = sub(s,
 'const menuitem_t menu_stimulus[] = {\n',
 MENU + 'const menuitem_t menu_stimulus[] = {\n',
 'ui.c: menu_bands table')

s = sub(s,
 '  { MT_ADV_CALLBACK,      0,    "SWEEP POINTS\\n " R_LINK_COLOR "%u",    menu_points_sel_acb },\n',
 '  { MT_ADV_CALLBACK,      0,    "SWEEP POINTS\\n " R_LINK_COLOR "%u",    menu_points_sel_acb },\n'
 '  { MT_ADV_CALLBACK,      0,    "BANDS\\n " R_LINK_COLOR "%s",           menu_bands_sel_acb },\n',
 'ui.c: STIMULUS entry')

wr(p, s)
