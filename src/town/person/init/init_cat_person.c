#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Register the cat with the state, script, animation and descriptor tables for slot 68. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_cat_person(TownObjectRecord *object, ObjectPosition *unused_position,
                     struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_CAT, town_slot_68_state_handlers,
                                     town_slot_68_indexed_handlers, town_slot_68_animation_tables,
                                     town_slot_68_descriptor);
}
