#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

/* Register TOWN_PERSON_BUNNY2 with its four data tables. */
void init_bunny2_person(TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BUNNY2, bunny2_state_handlers, bunny2_script_action_handlers,
                                     bunny2_animation_lists, bunny2_descriptor);
}
