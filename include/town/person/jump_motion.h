#ifndef TOWN_PERSON_JUMP_MOTION_H
#define TOWN_PERSON_JUMP_MOTION_H

#include "common.h"
#include "shared/town_object.h"

#include "town/person/motion.h"
void move_flag_object_with_step_minus_10(TownObjectRecord *object, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void move_flag_object_with_step_minus_15(TownObjectRecord *object, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

#endif
