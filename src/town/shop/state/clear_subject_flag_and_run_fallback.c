#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/event/object.h"
#include "town/shop/item_lookup.h"
#include "town/shop/state.h"

// Clear the subject flag and run the fallback actor handler if the check fails.
void stop_collider_and_try_item_pickup(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 scratch[6];

    subject->head.active = 0;
    if (pick_up_item_if_inventory_has_room(actor, subject, motion, sprite, scratch) == 0) {
        set_actor_motion_and_height_sprite(actor, subject, motion, sprite);
    }
}
