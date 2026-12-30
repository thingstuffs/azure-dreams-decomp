/* actor slot global state. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/horses.h"
#include "town/scene/resource_request_data.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/*
 * Registers the object as TOWN_PERSON_HORSE_75 with the horse tables, sets shared_animation and uses
 * loaded_town_sprite_bundle_slots[0] as animation resource.
 */
void init_horse_75_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_sprite_bundle_slots[0];
    register_object_slot_with_tables(actor, TOWN_PERSON_HORSE_75, horse_state_handlers, horse_script_action_handlers,
                                     horse_animation_lists, horse_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_HORSE_76 with the horse tables, sets shared_animation and uses
 * loaded_town_sprite_bundle_slots[0] as animation resource.
 */
void init_horse_76_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_sprite_bundle_slots[0];
    register_object_slot_with_tables(actor, TOWN_PERSON_HORSE_76, horse_state_handlers, horse_script_action_handlers,
                                     horse_animation_lists, horse_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_HORSE_77 with the horse tables, sets shared_animation and uses
 * loaded_town_sprite_bundle_slots[0] as animation resource.
 */
void init_horse_77_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_sprite_bundle_slots[0];
    register_object_slot_with_tables(actor, TOWN_PERSON_HORSE_77, horse_state_handlers, horse_script_action_handlers,
                                     horse_animation_lists, horse_descriptor);
}

/*
 * Registers the object as TOWN_PERSON_HORSE_78 with the horse tables, sets shared_animation and uses
 * loaded_town_sprite_bundle_slots[0] as animation resource.
 */
void init_horse_78_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    actor->shared_animation = 1;
    sprite->animation_resource = loaded_town_sprite_bundle_slots[0];
    register_object_slot_with_tables(actor, TOWN_PERSON_HORSE_78, horse_state_handlers, horse_script_action_handlers,
                                     horse_animation_lists, horse_descriptor);
}
