#include "common.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"

/* Choice predicate: returns the deepest floor, so the choice is taken only while that is zero. */
s32 get_deepest_floor_for_choice(struct SceneObjectSet *unused_0, s32 unused_1) {
    return get_deepest_floor();
}
