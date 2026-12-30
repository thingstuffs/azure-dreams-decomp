#include "common.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "slus/data.h"
#include "shared/object_node_flags.h"

/* Update callback of a cached actor message, installed by start_cached_actor_message_transition. */

/* Once the task it started is done, install the next update callback and read the VRAM blocks back. */
void read_vram_blocks_when_task_done(struct CachedActorMessage *message) {
    if (NODE_HEADER(message)->flags & NODE_TASK_DONE) {
        NODE_HEADER(message)->flags &= ~NODE_TASK_DONE;
        NODE_HEADER(message)->update_callback = D_800212DC;
        decompress_image_from_vram_blocks();
    }
}
