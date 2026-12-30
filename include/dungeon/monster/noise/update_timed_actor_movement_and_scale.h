#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/entity.h"
#include "dungeon/monster/noise/behavior.h"
#ifndef DUNGEON_OVL_7F43F800_P05_H
#define DUNGEON_OVL_7F43F800_P05_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "sdk/libgte.h"

struct SpriteFrameState;

extern u8 noise_hop_direction_frames[];
extern u8 noise_landing_direction_frames[];
void update_noise_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
#endif
