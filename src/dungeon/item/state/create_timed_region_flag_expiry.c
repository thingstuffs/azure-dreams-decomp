#include "common.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "dungeon/item/state.h"



/* Allocates a scene-list node, installs tick_holy_bell_room_timer and initializes its payload. */
ObjectNodeHeader *create_timed_region_flag_expiry(s32 unused0, s32 unused1, s32 unused2, s16 item_id, s16 room_index) {
    ObjectNodeHeader *object;
    RegionFlagExpiryBody *body;

    object = allocate_list_node(0, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = tick_holy_bell_room_timer;
        body = NODE_BODY(object);
        body->ticks_remaining = 0x40;
        body->item_id = item_id;
        body->room_index = room_index;
    }
    return object;
}
