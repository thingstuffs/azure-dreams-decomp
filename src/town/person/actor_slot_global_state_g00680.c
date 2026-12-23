/* actor slot global state. */
#include "town/person/slot_callbacks.h"
#include "town/person/actor_slot_global_state_g00680.h"
#include "town/scene/resource_request_data.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/*
 * Registers the object in scene slot 75 with the horse tables, sets shared_animation and uses
 * loaded_town_resource_attributes[0] as animation resource.
 */
void configure_actor_slot_75_and_copy_global(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_resource_attributes[0];
    register_object_slot_with_tables(actor, 0x4B, horse_state_handlers, horse_script_action_handlers, horse_animation_lists,
                  horse_descriptor);
}

/*
 * Registers the object in scene slot 76 with the horse tables, sets shared_animation and uses
 * loaded_town_resource_attributes[0] as animation resource.
 */
void configure_actor_slot_76_and_copy_global(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_resource_attributes[0];
    register_object_slot_with_tables(actor, 0x4C, horse_state_handlers, horse_script_action_handlers, horse_animation_lists,
                  horse_descriptor);
}

/*
 * Registers the object in scene slot 77 with the horse tables, sets shared_animation and uses
 * loaded_town_resource_attributes[0] as animation resource.
 */
void configure_actor_slot_77_and_copy_global(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_resource_attributes[0];
    register_object_slot_with_tables(actor, 0x4D, horse_state_handlers, horse_script_action_handlers, horse_animation_lists,
                  horse_descriptor);
}

/*
 * Registers the object in scene slot 78 with the horse tables, sets shared_animation and uses
 * loaded_town_resource_attributes[0] as animation resource.
 */
void configure_actor_slot_78_and_copy_global(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_resource_attributes[0];
    register_object_slot_with_tables(actor, 0x4E, horse_state_handlers, horse_script_action_handlers, horse_animation_lists,
                  horse_descriptor);
}
