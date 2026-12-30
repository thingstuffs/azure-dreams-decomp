#ifndef TOWN_SCENE_PLAYER_HOME_SPAWN_LISTS_AND_RANK_OFFSETS_H
#define TOWN_SCENE_PLAYER_HOME_SPAWN_LISTS_AND_RANK_OFFSETS_H
/* Build home spawn lists from the selection or script flags and position them by home rank. */

#include "common.h"
#include "town/scene/entry_output.h"
#include "town/scene/indexed_values_data.h"

#include "town/scene/home_value_records.h"
#include "town/scene/motion.h"

extern TownSpawnOffset *home_entry_list_kind_entries[3];
extern TownSpawnOffset *home_entry_list_mode_spawn_offsets[3];
extern TownSpawnOffset *home_large_block_mode_spawn_offsets[3];
extern TownSpawnOffset *home_entry_one_marked_spawn_offsets[3];
extern TownSpawnOffset *home_alternate_mode_spawn_offsets[3];
extern TownSpawnOffset *home_shared_mode_spawn_offsets[3];
extern TownSpawnOffset *home_four_record_mode_spawn_offsets[3];
extern TownSpawnOffset *home_selected_record_kind_entries[3];

/* The last record in each array carries the end flag. */
extern TownSpawnEntry town_selected_entry_output[13];
extern TownSpawnEntry home_selected_record_output[4];
extern TownSpawnEntry home_four_record_output[5];
extern TownSpawnEntry town_callback_output[3];
extern TownSpawnEntry home_three_record_output[4];

#include "town/scene.h"
TownSpawnEntry *build_four_home_spawn_offsets(void);
TownSpawnEntry *build_two_home_spawn_offsets(void);
TownSpawnEntry *build_three_home_spawn_offsets(void);

/* The home selection spawn list reserves fixed slots after its selectable entries. */
enum HomeSpawnSlot {
    HOME_SPAWN_FIRST_COMPANION = 8, /* Mark the companion slot for the first entry */
    HOME_SPAWN_OTHER_COMPANION = 9, /* Mark the alternate companion slot for other entries */
    HOME_SPAWN_SHARED = 10, /* Place the spawn that uses the shared home offsets */
    HOME_SPAWN_LARGE_BLOCK = 11, /* Place the spawn that uses the large block offsets */
};

#endif
