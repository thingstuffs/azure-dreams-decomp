#include "common.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"

/*
 * Clears status byte 0x15 and installs move_toward_view_reference with
 * count eight.
 */
void start_move_toward_view_reference(TownObjectRecord *object, MovingCollider *collider) {
    collider->head.active = 0;
    object->state_callback = &move_toward_view_reference;
    object->timer = 8;
}
