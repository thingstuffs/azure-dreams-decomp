#include "shared/entity.h"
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
extern void select_sprite_entry(void *, s16, s16);
extern void func_80047784(void *sprite, u8 value, s32 zero);
void spend_actor_mp(ActorRecord *entity, s32 base_reduction);

void on_actor_status_updated(void *actor);
extern u8 noise_hop_direction_frames[];
extern u8 noise_landing_direction_frames[];
void update_timed_actor_movement_and_scale(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_noise_behavior(ActorRecord *motion, ObjectPosition *render_ctx, SpriteFrameState *map_entity, ActorRecord *actor);
#endif
