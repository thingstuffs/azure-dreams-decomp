#include "common.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"

/* Choice predicate: shows the choice once a floor of the tower has been reached. */
s32 get_deepest_floor_for_choice(struct SceneObjectSet *unused_0, s32 unused_1) {
    return get_deepest_floor();
}
