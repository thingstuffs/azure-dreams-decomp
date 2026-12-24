#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "shared/object_node_flags.h"

void raise_object_flag_when_zero(TownCollectionLine *line) {
    if (line->state == 0) {
        u16 *flags = &NODE_HEADER(line)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= 0x8000;
    }
}
