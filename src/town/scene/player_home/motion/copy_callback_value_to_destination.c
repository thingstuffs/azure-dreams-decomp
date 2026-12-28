#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/home_value_records.h"

/* Gives the spawn entry the offsets that the list holds for the player's home rank. */
void copy_spawn_offsets_by_callback_index(TownSpawnEntry *destination, const void *offset_list) {
    const TownSpawnOffset *const *values = offset_list;

    copy_spawn_xy_offsets(destination, values[town_scene_root->services->get_player_homerank(0)]);
}
