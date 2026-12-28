#include "common.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"

/* Deactivates the collider and hands over to move_item_to_player_and_try_pickup with a timer of 8. */
void start_move_toward_view_reference(TownObjectRecord *object, MovingCollider *collider) {
    collider->head.active = 0;
    object->state_callback = &move_item_to_player_and_try_pickup;
    object->timer = 8;
}
