#ifndef DUNGEON_OVL_7F469800_P04_H
#define DUNGEON_OVL_7F469800_P04_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"

void update_troll_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
#include "dungeon/monster/troll.h"
#endif
