#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/scene.h"

/* Registers Patty with her pool handlers, animations and descriptor. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                            struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_PATTY, patty_pool_state_handlers,
                                     patty_pool_script_action_handlers, patty_pool_animation_lists,
                                     patty_pool_descriptor);
}
