#include "common.h"
#include "shared/object_node.h"

#include "town/scene/collision.h"
#include "town/menu/window.h"
#include "shared/position_views.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Turn the collider off, stop the object and start a countdown of 7 updates handled by
 * collide_until_timeout_then_retarget. */
void init_entity_countdown_handler(TownObjectRecord *record_data, MovingCollider *owner, ObjectPosition *motion,
                                   s32 unused_dispatch_param) {
    owner->head.active = 0;
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    record_data->state_callback = &collide_until_timeout_then_retarget;
    record_data->timer = 7;
    NODE_HEADER(record_data)->update_callback = &invoke_entity_callback_and_follow_up;
}
