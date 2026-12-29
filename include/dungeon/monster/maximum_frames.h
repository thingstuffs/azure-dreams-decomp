/* Imported maximum sprite frame tables. */
#ifndef DUNGEON_MONSTER_MAXIMUM_FRAMES_H
#define DUNGEON_MONSTER_MAXIMUM_FRAMES_H

#include "common.h"

/* Frame tables of Maximum. The spawn factory installs the default set, or the sleep set when it starts the monster
 * asleep; the others are set by its actions. */
extern u8 maximum_attack_direction_frames[];
extern u8 maximum_wake_direction_frames[];
extern u8 maximum_sleep_direction_frames[];

extern u8 maximum_direction_frames[];
extern u8 maximum_defeat_direction_frames[];

#endif
