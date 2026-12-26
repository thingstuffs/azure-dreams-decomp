/* Configure this callback using its own slot, table addresses and state constants. */
#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/object.h"

#include "shared/object_node.h"


/* Calls func_800C3050 with actor, 0x20, etto_state_handlers, etto_script_action_handlers, etto_animation_lists, etto_descriptor. */
#include "town/person/object_slots.h"

void init_etto_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    register_object_slot_with_tables(actor, TOWN_PERSON_ETTO, etto_state_handlers, etto_script_action_handlers, etto_animation_lists, etto_descriptor);
}
