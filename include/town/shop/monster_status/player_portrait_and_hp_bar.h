#ifndef TOWN_SHOP_MONSTER_STATUS_PLAYER_PORTRAIT_AND_HP_BAR_H
#define TOWN_SHOP_MONSTER_STATUS_PLAYER_PORTRAIT_AND_HP_BAR_H
/* Position the three status display parts and size the bars for current and maximum HP. Each bar's width and X
 * offset add up to 64. */

#include "common.h"
#include "shared/item_menu.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"


extern s32 status_display_shared_sprite_commands[];
extern SpritePartCommand hp_bar_sprite_commands[];

void *set_hp_bar_fill_width(SpritePartCommand *command, s16 amount);
void *layout_status_parts_with_hp_bar(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *texture);

#endif
