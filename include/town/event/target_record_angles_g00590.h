#ifndef TOWN_EVENT_TARGET_RECORD_ANGLES_G00590_H
#define TOWN_EVENT_TARGET_RECORD_ANGLES_G00590_H
struct ObjectPosition;
/* inferred-strong target_record_angles_g00590; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AC708, CL:town/func_800AC9AC, PD:town/engine:80100D18, PD:town/engine:80100D40, PD:town/engine:80100D42. */

#include "common.h"
#include "town/event/mesh_motion.h"
#include "town/event/motion_step_data.h"
#include "town/event/saved_motion_data.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "sdk/libgte.h"

typedef struct {
    u8 pad0[8];
    s16 field8;
    s16 fieldA;
    u8 padC[4];
    s32 field10;
    s32 field14;
    s32 field18;
} TownRecord;

extern TownRecord town_event_half_scale_mesh;
extern TownRecord town_event_full_scale_mesh;


extern Fixed1616 town_motion_offset_position[3];
extern PositionRotationPair town_event_motion_pair;

#include "town/menu/line_effects.h"

/* Functions defined in this translation unit. */
void queue_two_mesh_quad_sets(Fixed1616 target[3], struct ObjectPosition *setup_data);

#endif
