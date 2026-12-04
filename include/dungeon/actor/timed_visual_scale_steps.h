#ifndef DUNGEON_ACTOR_TIMED_VISUAL_SCALE_STEPS_H
#define DUNGEON_ACTOR_TIMED_VISUAL_SCALE_STEPS_H

#include "common.h"

typedef struct {
    u16 value[5];
} Record10;

/* Retail stores each five-halfword record in a word-aligned 12-byte slot.
 * Keep the local copies at ten bytes; the storage wrapper owns the two zero
 * tail bytes that genuine ASPSX does not add implicitly at section end. */
typedef struct {
    Record10 values;
} __attribute__((aligned(4))) ParameterRecord5;

#endif
