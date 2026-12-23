#ifndef DUNGEON_OVL_7F469800_P07_H
#define DUNGEON_OVL_7F469800_P07_H
#include "common.h"
#include "dungeon/monster/troll/path_frames.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/action_effects.h"

#include "shared/entity.h"















extern s32 get_entity_effect_value(ActorRecord *entry, s32 effect_id);
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
extern s32 generate_random_value(void);
#include "dungeon/actor/motion.h"

#include "dungeon/monster/troll_frames.h"


extern u8 troll_kind13_recovery_frames[];
extern u8 troll_kind14_recovery_frames[];
extern u8 troll_kind15_recovery_frames[];



void update_actor_activity_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_in);
void update_actor_action_animation_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);
void update_directional_action_display(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display_arg, ActorRecord *actor);
#include "dungeon/monster/troll.h"
#endif
