#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "shared/object_links.h"
#include "town/minigame/state.h"

/* Remove the aim line when the snowball starts rolling. */
void retire_line_effect_on_linked_phase(TownCollectionLine *line) {
    if (line->sequence->state == SNOWBALL_ROLL) {
        NODE_MARK_REMOVE(line);
    }
}
