#include "town/data.h"
#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Point scene_entry_b_data_pointer at scene_entry_b_initial_word. */
void initialize_scene_entry_data_b(void) {
    scene_entry_b_data_pointer = &scene_entry_b_initial_word;
}
