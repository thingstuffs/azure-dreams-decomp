#ifndef TOWN_SHOP_MONSTER_STATUS_TARGET_UPDATES_G00635_H
#define TOWN_SHOP_MONSTER_STATUS_TARGET_UPDATES_G00635_H
/* Release handled entries and change the monster status target: shared declarations. */

#include "town/shop/object.h"
#include "common.h"


#include "engine/resource.h"
#include "slus.h"
#include "town/shop/monster_status_display_chains_g00632.h"

/* Functions defined in this file. */
void release_monster_status_entries(ItemMenuPart **entries);
void change_monster_status_display_target(s32 objectAddress, struct ActorRecord *actor, s16 field08Value);

#endif
