#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "dungeon/actor/state.h"

typedef struct S_800ADB8C_0 {
    u8 * unk_00;
} S_800ADB8C_0;   /* arg0 in retire_effect_when_status_set */


/* Sets the record and global 0x8000 flags when the referenced byte is nonzero. */
void retire_effect_when_status_set(void *record_arg) {
    void *record = record_arg;

    if (*((S_800ADB8C_0 *)record)->unk_00 != 0) {
        NODE_HEADER(record)->flags = (u16) (NODE_HEADER(record)->flags | 0x8000);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
