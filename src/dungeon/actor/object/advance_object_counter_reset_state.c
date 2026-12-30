#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/town_object.h"
#include "dungeon/actor.h"
#include "dungeon/actor/object.h"
#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"
#include "town/person.h"

/* Decrement the object's counter and switch state with a ten-tick counter when it expires. */
void advance_object_counter_and_reset_state(TownObjectRecord *object, ObjectPosition *unused_position,
                                            struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        set_direction_animations(object, sprite, entity_countdown_entries);
        object->handler = &apply_setup_on_timeout_variant_3;
        object->timer = 10;
    }
}
