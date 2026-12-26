#include "shared/object_flags.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"
#include "dungeon/system.h"


/* Process an entity and set entity and global flags when the mode or callback permits. */
void release_entity_and_flag_removal(ItemViewBody *entity) {
    if (entity) {
        release_entity_children(entity);
        if (runtime_dispatch_state.mode == SCENE_CATEGORY_TOWN ||
            release_entity_mode_callbacks[entity->view_mode](entity->owner, entity->callback_context)) {
            NODE_HEADER(entity)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
