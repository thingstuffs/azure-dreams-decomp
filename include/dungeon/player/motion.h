#ifndef DUNGEON_PLAYER_MOTION_H
#define DUNGEON_PLAYER_MOTION_H

/* Function contracts owned by src/dungeon/player/motion/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void set_linked_actor_octant_facing(s32 index, s32 value);
void try_move_player(ActorRecord *move_state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void try_move_carrying_player(ActorRecord *controller, ObjectPosition *motion, SpriteFrameState *actor, ActorRecord *actor_data);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 resolve_player_input_facing(s16 direction_offset, s16 *flags, s16 *angle);

extern s16 dungeon_status_movement_frames_alias[];
extern u8 player_carry_move_frames[8];
#endif
