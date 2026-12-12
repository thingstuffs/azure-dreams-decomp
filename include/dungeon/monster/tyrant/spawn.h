#ifndef DUNGEON_MONSTER_TYRANT_SPAWN_H
#define DUNGEON_MONSTER_TYRANT_SPAWN_H

#include "common.h"

void *spawn_tyrant_in_slot_a(s16 input0, s16 input1, s16 input2, s16 input3);
void *spawn_tyrant_in_slot_d(s16 input0, s16 input1, s16 input2, s16 input3);

void *update_variant_part_brightness(s16 spawn_flags, s16 x, s16 y, s16 config_value);

#endif
