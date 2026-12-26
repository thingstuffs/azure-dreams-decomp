/* Configure this callback using its own slot, table addresses and state constants. */
#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"



/* Calls func_800C3050 with actor, 0x10, D_800D5358, D_800D535C, D_800D5328, D_800D5330. */
#include "town/person/object_slots.h"

void init_barry_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_BARRY, town_actor_slot_16_state_handlers, town_actor_slot_16_indexed_handlers, town_actor_slot_16_animation_tables, town_actor_slot_16_descriptor);
}
