#ifndef TOWN_SHOP_STAT_PANEL_H
#define TOWN_SHOP_STAT_PANEL_H
#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
/* Initialize display entries and draw entity statistics panels. */

#include "common.h"
#include "shared/runtime_dispatch.h"

int DrawSync(s32);

void LoadImage(void *, s32);

#include "slus/display_resource_cache_keys_data.h"
#include "engine/entity.h"
#include "town/shop/display_element_layout_g00630.h"
extern char *shop_mode_one_status_labels[2];
extern s32 status_name_line_prefix_text[3];
extern char *format_int_space_padded(s32 value, u16 width, char *dst);
#include "town/data.h"
extern u8 hp_mp_stat_line_separator[8];

extern char *strcat(char *dst, const char *src);
#include "town/shop/position.h"

/* Functions defined in this file. */
#include "town/shop/stat_panel_callbacks_api.h"
void initialize_three_display_entries(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *entry_value);
char *get_monster_status_label(ActorRecord *actor);
void draw_entity_stats_panel(ActorRecord *entity, ItemMenuPart **panel);

#endif
