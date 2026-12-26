#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/resource_request_data.h"
#include "town/person/actor_slot_global_state_g00680.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/state.h"



/*
 * Registers the object as TOWN_PERSON_KEWNE with its tables, sets shared_animation and uses
 * loaded_town_resource_attributes[0] as animation resource.
 */
void init_kewne_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_resource_attributes[0];
    register_object_slot_with_tables(actor, TOWN_PERSON_KEWNE, town_slot_2_state_handlers, town_slot_2_indexed_handlers, town_slot_2_animation_tables,
                  town_slot_2_descriptor);
}
