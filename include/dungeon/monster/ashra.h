#ifndef DUNGEON_MONSTER_ASHRA_H
#define DUNGEON_MONSTER_ASHRA_H
struct ActorRecord;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void *spawn_ashra(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void advance_actor_motion_action(ActorRecord *action_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void complete_actor_jump_to_destination(struct ActorRecord *jump, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_ashra_attack(ActorRecord *action, ObjectPosition *actor_id, SpriteFrameState *sprite, ActorRecord *actor);

/* Frame tables the spawn factory installs: the default set, and the set used
 * when it starts the monster asleep. */
extern u8 ashra_direction_frames[];
extern u8 ashra_sleep_direction_frames[];

extern u8 D_801739C0[];

#endif
