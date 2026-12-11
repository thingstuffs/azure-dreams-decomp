#ifndef DUNGEON_PLAYER_POSITION_H
#define DUNGEON_PLAYER_POSITION_H

/* Function contracts owned by src/dungeon/player/position/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "records/Rec_func_8008D024_arg0.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
s32 begin_front_tile_attack(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *position_arg, ActorRecord *actor_arg);
void begin_special_tile_transition(ActorRecord *state, ObjectPosition *unused_position, SpriteFrameState *entity, ActorRecord *actor);
void reset_actor_motion_at_sprite_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);




void advance_alternate_tile_center_motion(PlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor);
void advance_normal_tile_center_motion(PlayerRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s16 check_tile_entry_at_adjusted_height(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *state_data);

s16 find_flagged_tile_entry(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *lookup_context);

extern u8 player_reset_motion_direction_frames[];

#endif
