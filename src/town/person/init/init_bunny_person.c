#include "shared/town_person_ids.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register TOWN_PERSON_BUNNY with its four data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_bunny_person(TownObjectRecord *body, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(body, TOWN_PERSON_BUNNY, bunny_state_handlers, bunny_script_action_handlers,
                                     bunny_animation_lists, bunny_descriptor);
}
