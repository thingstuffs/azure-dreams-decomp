#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene/hooks.h"
#include "town/scene/object/active_sets.h"

#include "town/data.h"

/* Build the installed object sets and their selection lists and point the scene context at its resources, spawn
 * entries and image cache. */
void init_scene_object_lists_and_resources(void) {
    copy_flag_state_to_target(repeat_entry_source_flag_id, repeat_entry_flag_id);
    install_object_set_table();
    build_flag_pair_object_set_and_select_lists(installed_object_sets, rev_b_spawn_entries,
                                                rev_b_object_selection_buffer.entries);
    town_scene_root->resources = rev_b_keyed_entry_table;
    town_scene_root->spawn_entries = rev_b_spawn_entries;
    town_scene_root->cache_buffer = town_image_cache_buffer;
}
