#ifndef TOWN_PLAYER_ACTION_OBJECT_H
#define TOWN_PLAYER_ACTION_OBJECT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct TownPlayerRecord;

/* Routines that start an action of the player object; the town and the dungeon town map each link a copy. */
void init_action_object(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                        struct SpriteFrameState *sprite);
void begin_town_player_pickup(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                              struct SpriteFrameState *sprite);
void begin_town_player_input_action(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite);
void begin_player_fall_after_jump(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                  struct SpriteFrameState *unused_sprite);

#endif
