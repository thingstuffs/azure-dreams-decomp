#ifndef TOWN_SHOP_STATE_COUNTDOWN_UPDATES_G00558_H
#define TOWN_SHOP_STATE_COUNTDOWN_UPDATES_G00558_H
#include "town.h"
/* State countdown updates declarations. */

#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"


extern s32 find_nearest_empty_monster_spot(s32 record_set, ObjectPosition *position);
extern u8 shop_kind_19_target_entry;


void start_item_move_into_hut_slot(TownObjectRecord *object, struct MovingCollider *status, ObjectPosition *position, s32 unused_finish_ctx);

#endif
