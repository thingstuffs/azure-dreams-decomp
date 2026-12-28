#include "town/scene/home_value_records.h"
#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/entry_output.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/component_values_data.h"

#include "town/data.h"

// Prepares and returns the shared buffer using the selected entry's value.
TownSpawnEntry *prepare_selected_entry_buffer(s32 entryIndex) {
    TownSpawnEntry *sharedBuffer = home_selected_entry_spawn_entries;

    sharedBuffer[1].callback.word = town_selection_records[entryIndex].callback_id;
    copy_spawn_offsets_by_callback_index(sharedBuffer, home_leading_component_values);
    copy_spawn_offsets_by_callback_index(sharedBuffer + 1, middle_spawn_offsets);
    return sharedBuffer;
}
