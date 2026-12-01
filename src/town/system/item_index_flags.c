/* Item index flags and its file-private helper. */
#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/shop/item_lookup.h"
#include "town/scene/object.h"
#include "town/shop/item.h"

/* Sibling of w_800510DC.c / code9.c / code10.c: sets the "used"/flag bit
 * (0x8000) on a 16-bit flags field 2 bytes before a0, and on the global
 * 32-bit flags word D_800814A0. Here the target reuses a SINGLE lui-computed
 * base register across both the load and the store of D_800814A0 (no second
 * lui before the store), the "array/struct >8B" codegen shape noted in
 * w_800510DC.c rather than the two-independent-lui -G0 shape. */

extern void install_slot_record_with_extra_data(void *a0, void *a1); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

/*
 * Initializes tagged data in the object payload, unlinks the object from both scene lists, and
 * sets local and global removal flags.
 */
static void remove_object_with_item_data(void *object, void *update_data)
{
    install_slot_record_with_extra_data(update_data, (u8 *)object + 0x4C);
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    *(u16 *)((u8 *)object - 2) |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/*
 * Returns zero when get_item_chk finds no item; otherwise updates the indexed item data and
 * removal flags and returns one.
 */
s32 remove_object_if_item_found(void *object, void *unused_subject, struct ObjectPosition *unused_motion,
                                struct SpriteFrameState *unused_sprite, s32 *unused_work) {
    s32 item_index;

    item_index = get_item_chk();
    if (item_index == -1) {
        return 0;
    }
    remove_object_with_item_data(object, item_index);
    return 1;
}
