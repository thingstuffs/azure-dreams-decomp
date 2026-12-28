/* Imported cyclone sprite frame tables. */
#ifndef DUNGEON_MONSTER_CYCLONE_FRAMES_H
#define DUNGEON_MONSTER_CYCLONE_FRAMES_H

#include "common.h"

extern u8 cyclone_fade_direction_frames[8];
extern u8 cyclone_move_direction_frames[8];

extern u8 cyclone_attack_frames[];
extern u8 cyclone_wake_direction_frames[];

#include "shared/entity.h"
extern ActorActionHandler cyclone_callbacks[];

#endif
