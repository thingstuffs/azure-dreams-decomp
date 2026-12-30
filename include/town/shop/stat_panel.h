#ifndef TOWN_SHOP_STAT_PANEL_H
#define TOWN_SHOP_STAT_PANEL_H
#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "engine/util.h"
/* Set up the monster panel and show its name, level, HP and MP. */

#include "common.h"
#include "shared/runtime_dispatch.h"

#include "slus/display_resource_cache_keys_data.h"
#include "engine/entity.h"
#include "town/shop/monster_status/player_portrait_and_hp_bar.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
extern char *shop_mode_one_status_labels[2];
extern s32 status_name_line_prefix_text[3];
#include "town/data.h"
extern char hp_mp_stat_line_separator[8];

#include "town/shop/position.h"

#include "town/shop/stat_panel_callbacks_api.h"
void initialize_three_display_entries(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *texture);
char *get_monster_status_label(ActorRecord *actor);
void draw_entity_stats_panel(ActorRecord *entity, ItemMenuPart **panel);

#endif
