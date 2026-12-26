/* Scene slot context initialization. */
#include "shared/town_person_ids.h"
#include "town/scene/slot_initializers.h"
#include "town/scene/scene_slot_context_initialization_g00669.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Registers the object as TOWN_PERSON_BIG_BROTHER_KM using the four local setup tables. */
void init_big_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER_KM, town_slots_41_42_context_state_handlers, town_slots_41_42_context_indexed_handlers, town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}

/* Registers the object as TOWN_PERSON_LITTLE_BROTHER_KM using the four local setup tables. */
void init_little_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, TOWN_PERSON_LITTLE_BROTHER_KM, town_slots_41_42_context_state_handlers, town_slots_41_42_context_indexed_handlers, town_slots_41_42_context_animation_tables, town_slots_41_42_context_descriptor);
}
