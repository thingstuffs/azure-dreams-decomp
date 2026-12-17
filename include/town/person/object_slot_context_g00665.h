#ifndef TOWN_PERSON_OBJECT_SLOT_CONTEXT_G00665_H
#define TOWN_PERSON_OBJECT_SLOT_CONTEXT_G00665_H
/* Object slot context. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D5AC8, PD:town/engine:800D5AD0, PD:town/engine:800D5AF8, PD:town/engine:800D5AFC. */

#include "common.h"
#include "town/person.h"
#include "shared/town_object.h"

extern u8 librarian_shared_animation_tables[];
extern u8 librarian_shared_descriptor[];
extern u8 librarian_shared_state_handlers[];
extern u8 librarian_shared_indexed_handlers[];

extern s32 *town_actor_mode_13_animation_tables[];
extern PersonDescriptor town_actor_mode_13_descriptor;
extern TownIndexedHandler town_actor_mode_13_state_handlers[];
extern TownIndexedHandler town_actor_mode_13_indexed_handlers[];

extern s32 *town_slot_8_variant_animation_tables[];
extern PersonDescriptor town_slot_8_variant_descriptor;
extern TownIndexedHandler town_slot_8_variant_state_handlers[];
extern TownIndexedHandler town_slot_8_variant_indexed_handlers[];

#endif
