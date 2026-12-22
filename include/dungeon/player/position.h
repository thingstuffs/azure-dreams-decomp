#ifndef DUNGEON_PLAYER_POSITION_H
#define DUNGEON_PLAYER_POSITION_H

/* Prototypes of the functions defined in src/dungeon/player/position/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
s32 begin_front_tile_attack(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor_arg);
void begin_special_tile_transition(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void reset_actor_motion_at_sprite_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);




void advance_alternate_tile_center_motion(PlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor);
void advance_normal_tile_center_motion(PlayerRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor);

/* Functions and data declared for other files. */
s16 check_tile_entry_at_adjusted_height(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

s16 find_flagged_tile_entry(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 player_reset_motion_direction_frames[];

#endif
