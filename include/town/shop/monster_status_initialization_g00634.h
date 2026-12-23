#ifndef TOWN_SHOP_MONSTER_STATUS_INITIALIZATION_G00634_H
#define TOWN_SHOP_MONSTER_STATUS_INITIALIZATION_G00634_H
struct ShopFirstCallbackObject;
/* Initialize monster status state and entry objects: shared declarations. */

#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "common.h"

extern SpritePartCommand *shop_monster_type_sprite_commands[4];


void initialize_positioned_display_templates(ItemMenuPart *owner, StorageDisplayBlock *display,
                                             ItemMenuDisplayPosition *vector, s32 x, s32 y, s32 z);
extern void reset_monster_status_links(struct ShopFirstCallbackObject *status);

/* Functions defined in this file. */
SpritePartCommand *get_monster_status_type_data(s32 index);
void initialize_monster_status_state(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 type_id);
void initialize_monster_status_object(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 resourceIndex, s32 positionX, s32 positionY, s32 positionZ);

#endif
