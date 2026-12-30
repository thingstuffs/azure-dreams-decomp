#include "shared/town_person_ids.h"
#include "town/scene/object.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"
#include "town/scene.h"
#include "town/person/object_slots.h"
#include "town/scene/object_slots.h"

void init_cherrl_everyday_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_CHERRL, town_actor_response_state_handlers,
                                     town_actor_response_indexed_handlers, town_actor_response_animation_tables,
                                     &town_actor_response_descriptor);
}
