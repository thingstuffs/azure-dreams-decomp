#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"

/* Bind the owner node and its body before starting the ramp. */
void bind_shop_reset_object_ramp(ShopRecordResetObject *record_field, ObjectNodeHeader *owner) {
    ShopRecordResetObject *object = record_field;

    object->owner_node = owner;
    object->owner_body = NODE_BODY(owner);
    NODE_HEADER(record_field)->update_callback = &advance_five_step_fixed_point_ramp;
}
