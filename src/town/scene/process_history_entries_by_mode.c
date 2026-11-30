#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/history.h"
#include "town/scene.h"
#include "town.h"

extern Lookup group_history_slots[][3];

/* Invoke the callback for nonzero row entries using the selected mode and bounds. */
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"

void process_history_entries_by_mode(void) {
    TownStateRecord *state;
    s32 mode;
    s32 i;
    s32 j;
    u8 entry;

    state = town_scene_root->town_state;
    if (town_pair_table_has_first(1) != 0) {
        mode = 0;
    } else if (town_pair_table_has_first(2) != 0) {
        mode = 1;
    } else {
        mode = 2;
    }
    for (i = 0; i < 16; i++) {
        for (j = 0; j < group_history_slots[i][mode].flag; j++) {
            entry = state->history[i][j];
            if (entry == 0) {
                break;
            }
            town_scene_root->services->callback_2D0(get_indexed_vertex_and_trace(i, j, mode), entry, mode);
        }
    }
}
