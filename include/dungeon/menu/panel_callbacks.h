#ifndef DUNGEON_MENU_PANEL_CALLBACKS_H
#define DUNGEON_MENU_PANEL_CALLBACKS_H

#include "common.h"

struct SpritePartTexture;

typedef s32 (*hud_fade_predicate_fn)(void);

extern hud_fade_predicate_fn hud_widget_fade_predicates[3];
s32 check_global_record_field_zero(void);
s32 is_no_item_held(void);
s32 check_current_record_value_not_29(void);

extern char *hud_button_labels[];
extern struct SpritePartTexture *hud_icon_record_lists[];
#endif
