#include "town/player/state.h"
#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/entry_output.h"
#include "town/scene.h"

// In selection mode 2, attach the selected home spawn list to this choice, set pad13 and return zero. Otherwise return one.
s32 store_entry_buffer_in_mode_two(SceneObjectSet *set, s32 entry_index) {
    TownSpawnEntry *entryValue;
    SceneChoice *entriesBase;

    if (town_event_state->selection_mode == HOME_EVENT_SELECTED) {
        entryValue = prepare_selected_entry_buffer(town_event_state->selected_entry);
        entriesBase = set->choices.rows;
        entriesBase[entry_index].spawn_entries = entryValue;
        set_script_flag_bit(F_sbs01_pad13);
        return 0;
    }
    return 1;
}
