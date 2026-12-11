#include "common.h"
#include "shared/object_node.h"
#include "engine/graphics.h"

/* sub_obj is the body of a list node whose update callback this routine is (installed by
 * start_cached_actor_message_transition); its header is read through NODE_HEADER. */

extern int D_800212DC[8]; /* hi/lo global; only its address is used here */

/* Clear the node's flag 0x2000, install the next update callback and read the VRAM blocks back. */
void refresh_vram_blocks_on_flag(void *sub_obj)
{
    if (NODE_HEADER(sub_obj)->flags & 0x2000) {
        NODE_HEADER(sub_obj)->flags &= 0xDFFF;
        NODE_HEADER(sub_obj)->update_callback = &D_800212DC;
        read_vram_blocks_to_buffer();
    }
}
