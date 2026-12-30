#ifndef TOWN_PERSON_MOTHER_MOTHER_EVENT_MOTION_H
#define TOWN_PERSON_MOTHER_MOTHER_EVENT_MOTION_H
/* Mother's event movement: roaming inside her area, pausing, and returning to her starting point. */

#include "common.h"
#include "town/scene/collision.h"
#include "town/person.h"
#include "shared/town_object.h"
#include "town/person/object/set_direction_animations.h"

extern void func_800C7C3C(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
#include "town/person/object_setup.h"
extern TownAnimationSource mother_event_idle_heading_entries[];

extern TownAnimationSource mother_event_object_entries[];

extern s32 mother_event_ticks; /* frames left in the mother event pause or step */

void return_mother_event_to_origin(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void reset_mother_event_callback_on_expiry(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite,
                                           s32 check_arg);
void choose_mother_event_direction(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void start_mother_event_return(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
