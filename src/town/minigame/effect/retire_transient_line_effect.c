#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/minigame/effect.h"

/* Mark the line for removal when its state is zero. */
void retire_transient_line_effect(TownCollectionLine *line) {
    if (line->state == 0) {
        NODE_MARK_REMOVE(line);
    }
}
