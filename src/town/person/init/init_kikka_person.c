#include "shared/town_person_ids.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"

/* Register TOWN_PERSON_KIKKA with its four data tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void init_kikka_person(TownObjectRecord *body, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(body, TOWN_PERSON_KIKKA, town_slot_50_shared_state_handlers,
                                     town_slot_50_shared_indexed_handlers, town_slot_50_shared_animation_tables,
                                     town_slot_50_shared_descriptor);
}
