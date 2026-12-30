#ifndef DUNGEON_PLAYER_MOTION_H
#define DUNGEON_PLAYER_MOTION_H

/* Prototypes of the functions defined in src/dungeon/player/motion/. */
#include "common.h"
#include "shared/direction.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void set_linked_actor_octant_facing(s32 index, s32 octant);
void move_player_forward(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void move_carrying_player_forward(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                  ActorRecord *actor_data);

u16 resolve_player_input_facing(s16 direction_offset, s16 *input_flags, s16 *angle);
#define NO_INPUT_ANGLE ANGLE_MASK /* its result when no direction is pressed: -1, masked to one turn */

extern s16 dungeon_status_movement_frames_alias[];
extern u8 player_carry_move_frames[8];
#endif
