#ifndef DUNGEON_MENU_PANEL_CALLBACKS_H
#define DUNGEON_MENU_PANEL_CALLBACKS_H

#include "common.h"

union CommandSlot;

typedef s32 (*hud_fade_predicate_fn)(void);

extern hud_fade_predicate_fn hud_widget_fade_predicates[3];
s32 is_no_familiar_selected(void);
s32 is_no_item_held(void);
s32 is_player_outside_item_target_state(void);

extern char *hud_button_labels[];
extern union CommandSlot *hud_icon_record_lists[];
#endif
