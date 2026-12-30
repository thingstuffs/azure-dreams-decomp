/* State countdown updates. */
#include "town/scene/monster_hut/timed_item_slot_targeting.h"
#include "town/shop.h"
#include "town/scene/motion.h"
#include "shared/item_ids.h"
#include "town/shop_callbacks_api.h"

/* Stop the item, disable its collider and start a ten-tick move to the familiar's assigned hut slot or, for other
 * items, the nearest empty slot. */
void start_item_move_into_hut_slot(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *position,
                                   s32 unused_sprite) {
    s32 target_slot;
    collider->head.active = 0;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0;
    object->state_callback = move_item_into_hut_slot;
    object->timer = 10;
    if (object->item.kind == ITEM_KIND_FAMILIAR) {
        target_slot = familiar_hut_target_slot;
    } else {
        target_slot = find_nearest_empty_monster_spot(get_monster_hut_size_index(), position);
    }
    set_hut_slot_target(target_slot);
}

/* Applies the bounds and resolves collider overlap; when the countdown ends, starts the item's move into its hut slot.
 */
void collide_until_timeout_then_retarget(TownObjectRecord *object, struct MovingCollider *collider,
                                         ObjectPosition *position, s32 sprite) {
    apply_bound_adjustments(collider, position);
    resolve_collider_overlaps(collider, position);
    object->timer--;
    if (object->timer <= 0) {
        start_item_move_into_hut_slot(object, collider, position, sprite);
    }
}
