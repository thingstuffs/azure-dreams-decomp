#ifndef DUNGEON_MONSTER_SPAWN_SLOTS_H
#define DUNGEON_MONSTER_SPAWN_SLOTS_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Placed update and action entries and the frame tables installed by the slot spawners. */

/* Dreamin */
extern u8 dreamin_slot_b_direction_frames[];
extern u8 dreamin_slot_c_direction_frames[];
extern u8 dreamin_slot_d_direction_frames[];

#include "dungeon/monster/turn_dispatch.h"

#endif
