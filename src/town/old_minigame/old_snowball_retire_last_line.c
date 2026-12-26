#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

void old_snowball_retire_last_line(TownCollectionLine *line) {
    if (line->sequence->state == SNOWBALL_CURVE) {
        u16 *flags = &NODE_HEADER(line)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
