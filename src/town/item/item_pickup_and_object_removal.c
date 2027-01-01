/* Picking up a town item: adding it to the item list and removing its object. */
#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/shop/item_lookup.h"
#include "town/scene/object.h"
#include "town/shop/item.h"
#include "town/shop.h"
#include "engine/node.h"
#include "town/scene/list_setup.h"

/*
 * Adds the object's item to the item list at item_index, takes the object off the scene lists and marks it for
 * removal.
 */
static void add_item_to_inventory_and_remove_object(TownObjectRecord *object, s32 item_index) {
    add_item_and_store_familiar_snapshot(item_index, &object->item);
    unlink_scene_list_node(&object->collider.head);
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}

/* Returns 0 if the item list is full; else adds the object's item to it, marks the object for removal and returns 1. */
s32 pick_up_item_if_inventory_has_room(TownObjectRecord *object, struct MovingCollider *unused_collider,
                                       struct ObjectPosition *unused_motion, struct SpriteFrameState *unused_sprite,
                                       s32 *unused_work) {
    s32 item_index;

    item_index = get_item_chk();
    if (item_index == -1) {
        return 0;
    }
    add_item_to_inventory_and_remove_object(object, item_index);
    return 1;
}
