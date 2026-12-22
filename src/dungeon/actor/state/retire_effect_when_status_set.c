#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/state.h"



/* Sets the record and global 0x8000 flags when the referenced byte is nonzero. */
void retire_effect_when_status_set(StatusLinkedRenderBody *body) {
    if (*body->status != 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
