#ifndef TOWN_SHOP_MONSTER_STATUS_INITIALIZATION_G00634_H
#define TOWN_SHOP_MONSTER_STATUS_INITIALIZATION_G00634_H
struct ShopFirstCallbackObject;
/* Bind the actor and slot, start the panel opening and request the slot's picture. */

#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/menu_display.h"

extern SpritePartCommand *shop_monster_type_sprite_commands[4];


void initialize_positioned_display_templates(ItemMenuPart *owner, MenuDisplayBlock *display,
                                             ItemMenuDisplayPosition *vector, s32 x,
                                             MenuPartCoordinate y_arg, MenuPartCoordinate z_arg);
extern void reset_monster_status_links(struct ShopFirstCallbackObject *status);

SpritePartCommand *get_monster_status_type_data(s32 index);
void initialize_monster_status_state(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 slot_index);
void initialize_monster_status_object(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 slot_index, s32 positionX, s32 positionY, s32 positionZ);
s32 allocate_monster_status_parts(struct ShopFirstCallbackObject *status, s32 entry_count);

#endif
