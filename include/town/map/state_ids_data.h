#ifndef TOWN_MAP_STATE_IDS_DATA_H
#define TOWN_MAP_STATE_IDS_DATA_H

#include "common.h"

/* Timer values of the town map, in updates, indexed by TownMapBody.type_id; type 0 takes no input until the timer has
 * run out. */
extern s8 town_map_input_delay_ticks[];

#endif
