#ifndef DUNGEON_PLAYER_POSITION_H
#define DUNGEON_PLAYER_POSITION_H

/* Prototypes of the functions defined in src/dungeon/player/position/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
s16 begin_front_tile_attack(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor);
void begin_special_tile_transition(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void begin_player_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_alternate_tile_center_motion(PlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                                         ActorRecord *stats_actor);
void update_normal_tile_center_motion(PlayerRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite,
                                      ActorRecord *stats_actor);

s16 check_tile_entry_at_adjusted_height(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                        ActorRecord *actor);

s16 find_flagged_tile_entry(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor);

extern u8 player_defeat_direction_frames[];

#endif
