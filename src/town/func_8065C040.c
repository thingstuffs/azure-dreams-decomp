#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Point D_800183E8 at scene_entry_b_initial_word. */
void initialize_scene_entry_data_b(void) {
    D_800183E8 = &scene_entry_b_initial_word;
}
