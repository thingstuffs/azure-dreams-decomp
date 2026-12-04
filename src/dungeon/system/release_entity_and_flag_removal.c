#include "shared/object_flags.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"

typedef s32 (*Func)(s32, s32);

extern Func release_entity_mode_callbacks[];
extern struct { s32 v; s32 pad[2]; } D_800814A0;

/* Process an entity and set entity and global flags when the mode or callback permits. */
void release_entity_and_flag_removal(ItemViewBody *entity) {
    if (entity) {
        release_entity_children(entity);
        if (runtime_dispatch_state.mode == 1 || release_entity_mode_callbacks[entity->view_mode](entity->view_context, entity->callback_context)) {
            NODE_HEADER(entity)->flags |= NODE_REMOVE;
            D_800814A0.v |= OBJECT_REMOVE_PENDING;
        }
    }
}
