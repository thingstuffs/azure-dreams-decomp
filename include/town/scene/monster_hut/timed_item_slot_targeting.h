#ifndef TOWN_SCENE_MONSTER_HUT_TIMED_ITEM_SLOT_TARGETING_H
#define TOWN_SCENE_MONSTER_HUT_TIMED_ITEM_SLOT_TARGETING_H
#include "town.h"
/* State countdown updates declarations. */

#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"

extern s32 find_nearest_empty_monster_spot(s32 record_set, ObjectPosition *position);
extern u8 familiar_hut_target_slot;

void start_item_move_into_hut_slot(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *position,
                                   s32 unused_sprite);

#endif
