/* scene slot pair offsets. */
#include "shared/town_person_ids.h"
#include "town/person/slot_callbacks.h"
#include "town/person/scene_slot_pair_offsets_g00693.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Registers the object as TOWN_PERSON_POP with shared tables and sets the sprite palette to 0x40. */
void init_pop_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_POP, town_slots_57_62_state_handlers,
                                     town_slots_57_62_indexed_handlers, town_slots_57_62_animation_tables,
                                     town_slots_57_62_descriptor);
    sprite->clut = CLUT_ROWS(1);
}

/* Registers the object as TOWN_PERSON_BIG_BROTHER with shared tables and sets the sprite palette to 0x40. */
void init_big_brother_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                  struct SpriteFrameState *sprite) {
    register_object_slot_with_tables(object, TOWN_PERSON_BIG_BROTHER, town_slots_57_62_state_handlers,
                                     town_slots_57_62_indexed_handlers, town_slots_57_62_animation_tables,
                                     town_slots_57_62_descriptor);
    sprite->clut = CLUT_ROWS(1);
}
