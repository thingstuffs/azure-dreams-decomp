#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/event/object.h"
#include "town/shop/item_lookup.h"
#include "town/shop/state.h"

// Turn the item's collider off and try to pick it up; if the item list is full, set its motion state and height band sprite again.
void stop_collider_and_try_item_pickup(TownObjectRecord *actor, MovingCollider *collider, ObjectPosition *motion,
                                       SpriteFrameState *sprite) {
    s32 scratch[6];

    collider->head.active = 0;
    if (pick_up_item_if_inventory_has_room(actor, collider, motion, sprite, scratch) == 0) {
        set_actor_motion_and_height_sprite(actor, &collider->head, motion, sprite);
    }
}
