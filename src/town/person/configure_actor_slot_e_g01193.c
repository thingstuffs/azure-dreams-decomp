/* Configure actor slot e. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/configure_actor_slot_e_g01193.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

/*
 * Registers TOWN_PERSON_SHIN with the shared slot E tables.
 */
void init_shin_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_SHIN, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}

/*
 * Registers TOWN_PERSON_PEN with the shared slot E tables.
 */
void init_pen_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_PEN, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}

/*
 * Registers TOWN_PERSON_WOTTA with the shared slot E tables.
 */
void init_wotta_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_WOTTA, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}

/*
 * Registers TOWN_PERSON_LITTLE_BROTHER with the shared slot E tables.
 */
void init_little_brother_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_LITTLE_BROTHER, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}

/*
 * Registers TOWN_PERSON_NARRATOR with the shared slot E tables.
 */
void init_narrator_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_NARRATOR, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}

/*
 * Registers TOWN_PERSON_BUTLER with the shared slot E tables.
 */
void init_butler_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_BUTLER, shin_group_state_handlers, shin_group_script_action_handlers, shin_group_animation_lists, shin_group_descriptor);
}
