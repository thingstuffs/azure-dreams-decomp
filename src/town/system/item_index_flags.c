/* Item index flags and its file-private helper. */
#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/shop/item_lookup.h"
#include "town/scene/object.h"
#include "town/shop/item.h"
#include "town/shop.h"
#include "engine/node.h"


/*
 * Initializes tagged data in the object payload, unlinks the object from both scene lists, and
 * sets local and global removal flags.
 */
static void remove_object_with_item_data(TownObjectRecord *object, s32 item_index)
{
    install_slot_record_with_extra_data(item_index, &object->item);
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}

/*
 * Returns zero when get_item_chk finds no item; otherwise updates the indexed item data and
 * removal flags and returns one.
 */
s32 remove_object_if_item_found(TownObjectRecord *object, struct MovingCollider *unused_collider, struct ObjectPosition *unused_motion,
                                struct SpriteFrameState *unused_sprite, s32 *unused_work) {
    s32 item_index;

    item_index = get_item_chk();
    if (item_index == -1) {
        return 0;
    }
    remove_object_with_item_data(object, item_index);
    return 1;
}
