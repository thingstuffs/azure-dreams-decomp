#ifndef DUNGEON_ACTOR_PHASE_BODY_H
#define DUNGEON_ACTOR_PHASE_BODY_H

#include "common.h"

enum CylinderMotion {
    CYLINDER_ROTATE = 0,
    CYLINDER_SUMMIT_ROTATE = 1,
    CYLINDER_SCROLL = 2,
    CYLINDER_ROTATE_AND_OSCILLATE = 3
};

/* Payload allocated by create_circular_segment_object and updated by update_object_phase_counters. */
typedef struct ObjectPhaseBody {
    u16 ticks;
    s16 state;
    s16 unk_04;
    u16 angle_offset;
    u16 phase;
} ObjectPhaseBody;

void update_object_phase_counters(ObjectPhaseBody *obj);

#endif
