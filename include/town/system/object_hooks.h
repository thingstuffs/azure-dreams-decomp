#ifndef INCLUDE_TOWN_SYSTEM_OBJECT_HOOKS_H
#define INCLUDE_TOWN_SYSTEM_OBJECT_HOOKS_H

#include "common.h"
#include "shared/town_object.h"

void noop_user_data_object(void);


struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;

extern TownAnimationSource countdown_object_heading_entries[];
#endif
