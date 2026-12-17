#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Point D_80019270 at scene_entry_a_initial_word. */
void initialize_scene_entry_data_a(void) {
    D_80019270 = &scene_entry_a_initial_word;
}
