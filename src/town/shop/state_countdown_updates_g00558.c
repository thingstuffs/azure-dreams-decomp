/* State countdown updates. */
#include "town/shop/state_countdown_updates_g00558.h"
#include "town/shop.h"
#include "town/scene/motion.h"
#include "shared/item_ids.h"
#include "town/shop_callbacks_api.h"

/* Resets object state and passes the selected result to set_hut_slot_target. */
void start_item_move_into_hut_slot(TownObjectRecord *object, struct MovingCollider *status, ObjectPosition *position, s32 unused_finish_ctx) {
    s32 result;
    status->head.active = 0;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0;
    object->state_callback = move_item_into_hut_slot;
    object->timer = 0xA;
    if (object->item.kind == ITEM_KIND_FAMILIAR) {
        result = shop_kind_19_target_entry;
    } else {
        result = find_nearest_empty_monster_spot(get_monster_hut_size_index(), position);
    }
    set_hut_slot_target(result);
}

/*
 * Runs both context updates and resolves collider overlap, then decrements the 16-bit countdown
 * and resets object state when the signed result is zero or negative.
 */
void collide_until_timeout_then_retarget(TownObjectRecord *object, struct MovingCollider *update_ctx, ObjectPosition *position, s32 finish_ctx) {
    apply_bound_adjustments(update_ctx, position);
    resolve_collider_overlaps(update_ctx, position);
    object->timer--;
    if (object->timer <= 0) {
        start_item_move_into_hut_slot(object, update_ctx, position, finish_ctx);
    }
}
