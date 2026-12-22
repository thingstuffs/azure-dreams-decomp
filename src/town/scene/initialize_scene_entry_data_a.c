#include "town/data.h"
#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Point scene_entry_a_active_sets at scene_entry_a_initial_word. */
void initialize_scene_entry_data_a(void) {
    scene_entry_a_active_sets = &scene_entry_a_initial_word;
}
