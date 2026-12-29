#ifndef DUNGEON_PLAYER_MOTION_H
#define DUNGEON_PLAYER_MOTION_H

/* Prototypes of the functions defined in src/dungeon/player/motion/. */
#include "common.h"
#include "shared/direction.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void set_linked_actor_octant_facing(s32 index, s32 octant);
void try_move_player(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void try_move_carrying_player(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data);

/* Functions and data declared for other files. */
u16 resolve_player_input_facing(s16 direction_offset, s16 *flags, s16 *angle);
enum { NO_INPUT_ANGLE = ANGLE_MASK }; /* its result when no direction is pressed: -1, masked to one turn */

extern s16 dungeon_status_movement_frames_alias[];
extern u8 player_carry_move_frames[8];
#endif
