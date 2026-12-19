#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/town_object.h"
#include "dungeon/actor.h"
#include "dungeon/actor/object.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"
#include "town/person.h"



/* Decrement the object's counter and switch state with a ten-tick counter when it expires. */
void advance_object_counter_and_reset_state(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *sprite) {
    u16 remaining_ticks;

    remaining_ticks = object->timer - 1;
    object->timer = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        initialize_object_entries(object, sprite, entity_countdown_entries);
        object->handler = &apply_setup_on_timeout_variant_3;
        object->timer = 0xAU;
    }
}
