/* Scene slot initialization. */
#include "shared/town_person_ids.h"
#include "town/scene/slot_initializers.h"
#include "town/person/init/init_hunters_52_54_56.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Register Hunter 52 with the tables shared by hunters 52, 54 and 56. */
void init_hunter_52_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_52, town_slots_52_54_56_state_handlers,
                                     town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables,
                                     town_slots_52_54_56_descriptor);
}

/* Register Hunter 54 with the tables shared by hunters 52, 54 and 56. */
void init_hunter_54_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_54, town_slots_52_54_56_state_handlers,
                                     town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables,
                                     town_slots_52_54_56_descriptor);
}

/* Register Hunter 56 with the tables shared by hunters 52, 54 and 56. */
void init_hunter_56_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_HUNTER_56, town_slots_52_54_56_state_handlers,
                                     town_slots_52_54_56_indexed_handlers, town_slots_52_54_56_animation_tables,
                                     town_slots_52_54_56_descriptor);
}
