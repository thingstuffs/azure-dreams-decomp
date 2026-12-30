#ifndef TOWN_PERSON_JUMP_MOTION_H
#define TOWN_PERSON_JUMP_MOTION_H

#include "common.h"
#include "shared/town_object.h"

#include "town/person/motion.h"
void update_flag_object_jump_at_speed_10(TownObjectRecord *object, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);
void update_flag_object_jump_at_speed_15(TownObjectRecord *object, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

#endif
