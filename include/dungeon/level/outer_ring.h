#ifndef DUNGEON_LEVEL_OUTER_RING_H
#define DUNGEON_LEVEL_OUTER_RING_H
#include "common.h"

/* Sixteen perimeter offsets used after the eight adjacent tiles. */
extern s16 outer_ring_dx[];
extern s16 outer_ring_dy[];

/* The outer_ring_dx and outer_ring_dy tables describe the perimeter two tiles away. */
enum OuterRingSize {
    OUTER_RING_COUNT = 0x10, /* Visit all sixteen outer positions after trying the eight neighbors */
};

/* Index range of the outer_ring_dx and outer_ring_dy perimeter tables. */
enum OuterRingIndex {
    OUTER_RING_MASK = 15, /* Wrap an angular sector or search index around the outer perimeter */
};

#endif
