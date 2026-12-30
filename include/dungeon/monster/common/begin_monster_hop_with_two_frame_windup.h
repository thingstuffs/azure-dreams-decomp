#include "shared/entity.h"
#ifndef DUNGEON_MONSTER_COMMON_BEGIN_MONSTER_HOP_WITH_TWO_FRAME_WINDUP_H
#define DUNGEON_MONSTER_COMMON_BEGIN_MONSTER_HOP_WITH_TWO_FRAME_WINDUP_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"

// Initializes the state and applies a table entry selected by the combined source and global index.
struct SpriteFrameState;
extern u8 noise_hop_start_direction_frames[9];
void begin_monster_hop_with_two_frame_windup(ActorRecord *body, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite, ActorRecord *actor);
#endif
