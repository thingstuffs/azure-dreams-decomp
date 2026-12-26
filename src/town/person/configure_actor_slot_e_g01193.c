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
    register_object_slot_with_tables(actor, TOWN_PERSON_SHIN, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Registers TOWN_PERSON_PEN with the shared slot E tables.
 */
void init_pen_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_PEN, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Registers TOWN_PERSON_WOTTA with the shared slot E tables.
 */
void init_wotta_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_WOTTA, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Registers TOWN_PERSON_LITTLE_BROTHER with the shared slot E tables.
 */
void init_little_brother_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_LITTLE_BROTHER, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Registers TOWN_PERSON_NARRATOR with the shared slot E tables.
 */
void init_narrator_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_NARRATOR, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}

/*
 * Registers TOWN_PERSON_BUTLER with the shared slot E tables.
 */
void init_butler_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_BUTLER, scene_slot_e_value_58, scene_slot_e_value_5c, scene_slot_e_value_7c, scene_slot_e_value_80);
}
