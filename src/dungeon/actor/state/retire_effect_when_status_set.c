#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/state.h"



/* Sets the record and global 0x8000 flags when the referenced byte is nonzero. */
void retire_effect_when_status_set(StatusLinkedRenderBody *record) {
    if (*record->status != 0) {
        NODE_HEADER(record)->flags = (u16) (NODE_HEADER(record)->flags | NODE_REMOVE);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
