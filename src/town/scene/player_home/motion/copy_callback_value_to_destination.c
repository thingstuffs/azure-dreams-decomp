#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/home_value_records.h"

/* Pass the callback-selected table value to the destination handler. */
void copy_callback_value_to_destination(TownSpawnEntry *destination, const void *offset_list) {
    const TownSpawnOffset *const *values = offset_list;

    copy_town_record_pair_fields(destination, values[town_scene_root->services->get_player_homerank(0)]);
}
