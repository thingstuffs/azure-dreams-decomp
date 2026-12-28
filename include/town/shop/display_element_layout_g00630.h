#ifndef TOWN_SHOP_DISPLAY_ELEMENT_LAYOUT_G00630_H
#define TOWN_SHOP_DISPLAY_ELEMENT_LAYOUT_G00630_H
/* Lay out three display elements and complementary values: shared declarations. */

#include "common.h"
#include "shared/item_menu.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"


extern s32 status_display_shared_sprite_commands[];
extern SpritePartCommand hp_bar_sprite_commands[];

void *set_hp_bar_fill_width(SpritePartCommand *command, s16 amount);
void *layout_status_parts_with_hp_bar(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *content);

#endif
