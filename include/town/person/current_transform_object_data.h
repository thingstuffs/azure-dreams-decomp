#ifndef TOWN_PERSON_CURRENT_TRANSFORM_OBJECT_DATA_H
#define TOWN_PERSON_CURRENT_TRANSFORM_OBJECT_DATA_H

#include "common.h"

struct CollisionBounds;
struct TownObjectRecord;

/* One bounds pointer per transform state, indexed by the object byte at +0x94. */
extern struct CollisionBounds *person_transform_defaults[6];

/* Current town object selected for transform callbacks (0x800FE4A0). */
extern struct TownObjectRecord *current_transform_object;

/* Checked transform handler for process_checked_transform_object. */
void D_800C26C0(struct TownObjectRecord *object, s32 check_value_1, s32 check_value_2, s32 check_value_3);

#endif
