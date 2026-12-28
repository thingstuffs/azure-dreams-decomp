#ifndef DUNGEON_ACTOR_TIMED_VISUAL_SCALE_STEPS_H
#define DUNGEON_ACTOR_TIMED_VISUAL_SCALE_STEPS_H

#include "common.h"

typedef struct {
    u16 scales[5];
} Record10;

/* A table of five scale steps in a word-aligned slot of 12 bytes; a local copy takes only the ten bytes of the
 * steps. */
typedef struct {
    Record10 scale_steps;
} __attribute__((aligned(4))) ParameterRecord5;

#endif
