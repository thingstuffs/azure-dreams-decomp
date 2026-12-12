#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/flags.h"
#include "town/data.h"

void raise_object_flag_when_linked_state_7(TownCollectionLine *line) {
    if (line->sequence->state == 7) {
        u16 *flags = &NODE_HEADER(line)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
    }
}
