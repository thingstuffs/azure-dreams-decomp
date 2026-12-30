#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Ghosh with his pool handlers, animations and descriptor. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_ghosh_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                            struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GHOSH, ghosh_pool_state_handlers,
                                     ghosh_pool_script_action_handlers, ghosh_pool_animation_lists,
                                     ghosh_pool_descriptor);
}
