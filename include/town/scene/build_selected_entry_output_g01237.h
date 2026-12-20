#ifndef TOWN_SCENE_BUILD_SELECTED_ENTRY_OUTPUT_G01237_H
#define TOWN_SCENE_BUILD_SELECTED_ENTRY_OUTPUT_G01237_H
/* Build selected entry output. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PR:town/ll34_3e5000_80016000:80017ADC, PR:town/ll34_3e5000_80016000:80017AE8, PR:town/ll34_3e5000_80016000:80017AF4, PR:town/ll34_3e5000_80016000:80017B00, PR:town/ll34_3e5000_80016000:80017B0C, PR:town/ll34_3e5000_80016000:80017B18. */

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

/* Functions defined in this translation unit. */
#include "town/scene.h"
TownSpawnEntry *build_four_record_value_block(void);
TownSpawnEntry *build_two_record_value_block(void);
TownSpawnEntry *build_three_record_value_block(void);

#endif
