#ifndef TOWN_PERSON_ACTOR_SLOT_GLOBAL_STATE_G00680_H
#define TOWN_PERSON_ACTOR_SLOT_GLOBAL_STATE_G00680_H
/* shared declarations for actor slot global state. */

/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/town_object.h"

extern void **horse_animation_lists[];
extern PersonDescriptor horse_descriptor[];
extern TownStateHandler horse_state_handlers[];
extern TownIndexedHandler horse_script_action_handlers[];

#endif
