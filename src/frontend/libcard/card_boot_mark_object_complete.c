#include "common.h"
#include "shared/object_node.h"

#include "shared/object_flags.h"
#include "frontend/libcard.h"
/* Asks for the removal of the object. */
void card_boot_mark_node_for_removal(ObjectNodeHeader *object) {
    u16 of = object->flags;
    int gf = object_flag_block.flags;
    object->flags = of | NODE_REMOVE;
    object_flag_block.flags = gf | OBJECT_REMOVE_PENDING;
}
