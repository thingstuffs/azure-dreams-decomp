#ifndef DUNGEON_MONSTER_MAXIMUM_H
#define DUNGEON_MONSTER_MAXIMUM_H
#include "dungeon/monster/maximum_frames.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void advance_maximum_attack_animation(ActorRecord *action, ObjectPosition *actor_id, SpriteFrameState *animation, ActorRecord *actor);

void *spawn_maximum(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */

void maximum_action_continuation_address(ActorRecord *body, ObjectPosition *position,
                                         SpriteFrameState *sprite, ActorRecord *actor);

void choose_maximum_move(ActorRecord *move_state, ObjectPosition *caller_context, SpriteFrameState *position_arg, ActorRecord *actor_arg);

#endif
