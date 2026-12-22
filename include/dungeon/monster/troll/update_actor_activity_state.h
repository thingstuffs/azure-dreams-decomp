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















extern s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
extern s32 func_80042900(ActorRecord *entry, s32 effect_id);
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
extern s32 generate_random_value(void);
extern void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor_in);
extern s32 begin_ready_actor_directional_action(ActorRecord *, ObjectPosition *, SpriteFrameState *, u8 *);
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
