/* Scene slot context initialization. */
#include "shared/town_person_ids.h"
#include "town/scene/slot_initializers.h"
#include "town/person/init/init_km_brothers.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Register Big Brother KM with the context tables shared by slots 41 and 42. */
void init_big_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER_KM, town_slots_41_42_context_state_handlers,
                                     town_slots_41_42_context_indexed_handlers,
                                     town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}

/* Register Little Brother KM with the context tables shared by slots 41 and 42. */
void init_little_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                   struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_LITTLE_BROTHER_KM, town_slots_41_42_context_state_handlers,
                                     town_slots_41_42_context_indexed_handlers,
                                     town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}
