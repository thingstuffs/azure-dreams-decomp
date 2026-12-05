#include "common.h"
#include "town/map/effect.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/state.h"
#include "town/scene/object.h"

/* Process a record with a zero status byte and set its header and global flags. */
void retire_record_when_status_clear(TownObjectRecord *object) {

    if (*object->spawn_active == 0) {
        unlink_scene_list_node(object);
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
