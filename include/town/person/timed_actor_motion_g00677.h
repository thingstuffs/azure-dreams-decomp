#ifndef TOWN_PERSON_TIMED_ACTOR_MOTION_G00677_H
#define TOWN_PERSON_TIMED_ACTOR_MOTION_G00677_H
/* Timed movement along negative Y followed by a short slide. */

#include "common.h"
#include "shared/town_object.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/entity.h"

extern TownAnimationSource mia_stalker_turn_heading_entries[];
void slide_until_countdown_expires(TownObjectRecord *object, ObjectPosition *position);

void decrement_entity_timer_updating_motion(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);

#endif
