#ifndef TOWN_PERSON_TIMED_ACTOR_MOTION_G00677_H
#define TOWN_PERSON_TIMED_ACTOR_MOTION_G00677_H
/* shared declarations for timed actor motion. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D6268. */

#include "common.h"
#include "shared/town_object.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/entity.h"

extern void D_800C8FF0(TownObjectRecord *, ObjectPosition *, void *);
extern s32 mia_stalker_turn_heading_entries[];
void slide_until_countdown_expires(TownObjectRecord *object, ObjectPosition *position);

void decrement_entity_timer_updating_motion(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *context);

#endif
