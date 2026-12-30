#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Vivian with her pool handlers, animations and descriptor. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_vivian_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_VIVIAN, vivian_pool_state_handlers,
                                     vivian_pool_indexed_handlers, vivian_pool_animation_tables,
                                     vivian_pool_descriptor);
}
