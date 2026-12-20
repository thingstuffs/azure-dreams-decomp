#include "common.h"
#include "shared/object_node.h"

#include "town/scene/collision.h"
#include "town/menu/window.h"
#include "shared/position_views.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Clear the state fields and initialize the record handlers and mode. */
void init_entity_countdown_handler(TownObjectRecord *record_data, MovingCollider *owner, ObjectPosition *values,
                                   s32 unused_dispatch_param) {
    owner->head.active = 0;
    values->velocity_x.v = 0;
    values->velocity_y.v = 0;
    values->velocity_z.v = 0;
    record_data->state_callback.as_pm = &update_entity_until_countdown_ends;
    record_data->timer = 7;
    NODE_HEADER(record_data)->update_callback = &invoke_entity_callback_and_follow_up;
}
