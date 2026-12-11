#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "slus.h"
#include "shared/entity.h"

/* Guards on a0's byte field at offset 0x9B == 0xFF: if so, marks bit 0x8000
 * on a0's 16-bit flags word located 2 bytes before the parameter itself,
 * and marks bit 0x8000 on the global 32-bit flags word D_800814A0 (same
 * global/sibling shape as propagate_task_flag_to_parent/flag_removal_when_value_zero/set_object_cleanup_flag).
 * Afterward unconditionally forwards a2 to func_800478B8. Matches at
 * gcc 2.7.2 -O2 -G0: a plain `extern int D_800814A0;` scalar with
 * small-data disabled forces lui/%hi + lw|sw/%lo addressing. */

typedef struct {
    u8 pad[0x9B + 1];
} S_800D2200_a0;

/* Marks the record and global flags for a sentinel byte, then processes the target. */
void advance_sprite_removing_on_sentinel(S_800D2200_a0 *record, ObjectPosition *unused, void *target)
{
    if (record->pad[0x9B] == 0xFF) {
        NODE_HEADER(record)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    advance_sprite_animation_and_textures(target);
}
