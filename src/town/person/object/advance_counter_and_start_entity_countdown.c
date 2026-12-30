#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "town/person/object.h"

/* Count the object's timer down; when it expires, reload its entries and start a six-tick
 * update_entity_countdown. */
void update_counter_and_start_entity_countdown(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        set_direction_animations(object, sprite, entity_countdown_entries);
        object->handler = update_entity_countdown;
        object->timer = 6;
    }
}
