#ifndef TOWN_PERSON_MOTION_MOTHER_EVENT_HOVER_AND_DRIFT_H
#define TOWN_PERSON_MOTION_MOTHER_EVENT_HOVER_AND_DRIFT_H
/* Bob 76 units above the ground and drift eight units along positive Y per tick while the timer runs. */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person/lookup_motion.h"

#include "town/person/position.h"
void hover_person_and_drift_while_timed(TownObjectRecord *object, ObjectPosition *position);

#endif
