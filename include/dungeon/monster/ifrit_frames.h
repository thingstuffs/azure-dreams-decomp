/* Imported ifrit sprite frame tables. */
#ifndef DUNGEON_MONSTER_IFRIT_FRAMES_H
#define DUNGEON_MONSTER_IFRIT_FRAMES_H

#include "common.h"
#include "shared/vector.h"

extern u8 ifrit_frame_set[];

/* Horizontal (x) and vertical (y) sprite scales of the eight hop frames; 0x1000 is 1.0. hop_ifrit_to_tile copies the
 * whole table to its stack. */
typedef struct HopScaleTable {
    UnsignedPair16 point[8];
} HopScaleTable;

extern const HopScaleTable ifrit_hop_scale_pairs;

#endif
