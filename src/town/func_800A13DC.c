#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/scene/object.h"
#include "town.h"
#include "shared/town_object.h"
#include "shared/object_node.h"

/* Sibling of w_800510DC.c / code9.c / code10.c: sets the "used"/flag bit
 * (0x8000) on a 16-bit flags field 2 bytes before a0, and on the global
 * 32-bit flags word D_800814A0. Here the target reuses a SINGLE lui-computed
 * base register across both the load and the store of D_800814A0 (no second
 * lui before the store), the "array/struct >8B" codegen shape noted in
 * w_800510DC.c rather than the two-independent-lui -G0 shape. */

extern void install_slot_record_with_extra_data(s32 entry_index, void *source);

/* Install the item record for the found slot index into the object, then unlink it and set its local and global removal flags. */
void remove_object_with_item_data(TownObjectRecord *object, s32 item_index)
{
    install_slot_record_with_extra_data(item_index, &object->item_subtype);
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    NODE_HEADER(object)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
