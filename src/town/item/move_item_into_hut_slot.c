#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/scene/collision.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/vector.h"
#include "town/script/sync_resident_flags_with_hut_familiars.h"
#include "shared/town_object.h"
#include "engine/node.h"
#include "town.h"
#include "town/player/position.h"
#include "town/scene/object.h"
#include "town/shop.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "engine/object.h"
#include "town/shop/target_position_data.h"

/* Move halfway toward the hut slot and resolve collisions. On timeout store the item, remove its scene object and
 * sync the hut familiar flags. */
#include "town/shop_callbacks_api.h"
#include "town/scene/list_setup.h"

void move_item_into_hut_slot(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion) {
    u16 *flags;
    s32 *global_flags;
    u16 node_flags;

    motion->velocity_x.v = (shop_target_position.x.v - motion->x.v) / 2;
    motion->velocity_y.v = (shop_target_position.y.v - motion->y.v) / 2;
    motion->velocity_z.v = (shop_target_position.z.v - motion->z.v) / 2;
    add_motion_deltas_to_position(motion);
    apply_bound_adjustments(collider, motion);
    resolve_collider_overlaps(collider, motion);
    object->timer--;
    if (object->timer <= 0) {
        itm_mon_koyaw_set(shop_target_entry_index, &object->item, &town_slot_snapshot, 0);
        unlink_scene_list_node(&object->collider.head);
        unlink_node_if_registered(object);
        flags = &NODE_HEADER(object)->flags;
        node_flags = *flags;
        global_flags = &object_flag_block.flags;
        *flags = node_flags | NODE_REMOVE;
        *global_flags |= OBJECT_REMOVE_PENDING;
        sync_resident_flags_with_hut_familiars();
    }
}
