#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/* Sets up Cherrl with the in-bed tables and selects collision bounds 1. */
#include "town/person/object_slots.h"
#include "town/person/object.h"
#include "town/person/object_slot_context_g00665.h"

void init_cherrl_in_bed_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_CHERRL, town_actor_mode_13_state_handlers,
                                     town_actor_mode_13_indexed_handlers, town_actor_mode_13_animation_tables,
                                     &town_actor_mode_13_descriptor);
    actor->bounds_index = TOWN_BOUNDS_CHERRL;
}
