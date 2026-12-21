#include "common.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"

/* Use the current state count as the choice predicate. */
s32 read_current_state_value(struct TownObjectSet *unused_0, s32 unused_1) {
    return get_town_state_count();
}
