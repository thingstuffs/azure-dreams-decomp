/* Scene slot pair initialization. */
#include "shared/town_person_ids.h"
#include "town/scene/slot_initializers.h"
#include "town/scene/scene_slot_pair_initialization_g00694.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Registers the object as TOWN_PERSON_BIG_BROTHER_KM with shared tables and sets the sprite palette to 0x40. */
void init_big_brother_km_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                     struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER_KM, town_slots_41_42_state_handlers,
                                     town_slots_41_42_indexed_handlers, town_slots_41_42_animation_tables,
                                     town_slots_41_42_descriptor);
    sprite->clut = CLUT_ROWS(1);
}

/* Registers the object as TOWN_PERSON_LITTLE_BROTHER_KM with shared tables and sets the sprite palette to 0x40. */
void init_little_brother_km_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_LITTLE_BROTHER_KM, town_slots_41_42_state_handlers,
                                     town_slots_41_42_indexed_handlers, town_slots_41_42_animation_tables,
                                     town_slots_41_42_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
