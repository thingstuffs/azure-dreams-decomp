#ifndef TOWN_SHOP_MONSTER_STATUS_CLEANUP_AND_TARGET_CHANGES_H
#define TOWN_SHOP_MONSTER_STATUS_CLEANUP_AND_TARGET_CHANGES_H
/* Release the old status entries, switch actor and slot, then rebuild and request a reload. */

#include "town/shop/object.h"
#include "common.h"

#include "engine/resource.h"
#include "slus.h"
#include "town/shop/monster_status/monster_status_display_chains.h"

void release_monster_status_entries(ItemMenuPart **entries);
void change_monster_status_display_target(ObjectNodeHeader *object, struct ActorRecord *actor, s16 slot_index);

#endif
