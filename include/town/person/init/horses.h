#ifndef TOWN_PERSON_INIT_HORSES_H
#define TOWN_PERSON_INIT_HORSES_H
/* Shared animation, descriptor and handler tables for horses in slots 75 through 78. */

#include "common.h"
#include "shared/town_object.h"

extern TownAnimationSource *horse_animation_lists[];
extern PersonDescriptor horse_descriptor[];
extern TownStateHandler horse_state_handlers[];
extern TownIndexedHandler horse_script_action_handlers[];

#endif
