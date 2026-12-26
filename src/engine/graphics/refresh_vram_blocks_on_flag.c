#include "common.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "shared/object_node_flags.h"

/* sub_obj is the body of a list node whose update callback this routine is (installed by
 * start_cached_actor_message_transition); its header is read through NODE_HEADER. */

/* Once the task it started is done, install the next update callback and read the VRAM blocks back. */
void refresh_vram_blocks_on_flag(struct CachedActorMessage *message)
{
    if (NODE_HEADER(message)->flags & NODE_TASK_DONE) {
        NODE_HEADER(message)->flags &= ~NODE_TASK_DONE;
        NODE_HEADER(message)->update_callback = D_800212DC;
        read_vram_blocks_to_buffer();
    }
}
