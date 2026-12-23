#ifndef TOWN_PERSON_OBJECT_SLOT_CONTEXT_G00665_H
#define TOWN_PERSON_OBJECT_SLOT_CONTEXT_G00665_H
/* Object slot context. */

#include "common.h"
#include "town/person.h"
#include "shared/town_object.h"

extern void **librarian_shared_animation_tables[];
extern PersonDescriptor librarian_shared_descriptor[];
extern TownStateHandler librarian_shared_state_handlers[];
extern TownIndexedHandler librarian_shared_indexed_handlers[];

extern void **town_actor_mode_13_animation_tables[];
extern PersonDescriptor town_actor_mode_13_descriptor;
extern TownStateHandler town_actor_mode_13_state_handlers[];
extern TownIndexedHandler town_actor_mode_13_indexed_handlers[];

extern void **town_slot_8_variant_animation_tables[];
extern PersonDescriptor town_slot_8_variant_descriptor;
extern TownIndexedHandler town_slot_8_variant_state_handlers[];
extern TownIndexedHandler town_slot_8_variant_indexed_handlers[];

#endif
