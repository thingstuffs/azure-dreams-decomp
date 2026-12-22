#ifndef TOWN_SHOP_DISPLAY_ELEMENT_LAYOUT_G00630_H
#define TOWN_SHOP_DISPLAY_ELEMENT_LAYOUT_G00630_H
/* Lay out three display elements and complementary values: shared declarations. */

#include "common.h"
#include "shared/item_menu.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"


extern s32 status_display_shared_sprite_commands[];
extern SpritePartCommand hp_bar_sprite_commands[];

/* Functions defined in this file. */
void *set_complementary_entry_bytes(SpritePartCommand *command, s16 amount);
void *layout_three_display_elements(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *content);

#endif
