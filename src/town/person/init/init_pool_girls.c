/* scene slot pair setup. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/init/init_pool_girls.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object as TOWN_PERSON_GIRL1 with shared tables and sets the sprite palette to 0x40. */
void init_girl1_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                            struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GIRL1, town_slots_83_84_state_handlers,
                                     town_slots_83_84_indexed_handlers, town_slots_83_84_animation_tables,
                                     town_slots_83_84_descriptor);
    sprite->clut = CLUT_ROWS(1);
}

/* Registers the object as TOWN_PERSON_GIRL2 with shared tables and sets the sprite palette to 0x40. */
void init_girl2_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                            struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_GIRL2, town_slots_83_84_state_handlers,
                                     town_slots_83_84_indexed_handlers, town_slots_83_84_animation_tables,
                                     town_slots_83_84_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
