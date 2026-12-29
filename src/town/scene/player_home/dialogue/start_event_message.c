#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/dialogue.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* In dispatch state 1, reserve the selected town sequence, advance the state and set F_sbs01_pad19; return 1, or 0 in
 * any other state. */
s32 reserve_event_sequence_and_advance(void) {
    TownEventArgumentPair16 *argument_pair;

    if (town_event_state->dispatchState == HOME_DISPATCH_PENDING) {
        argument_pair = select_event_data_table(0, town_event_state->selection_mode);
        town_scene_root->services->town_seq_reserve(argument_pair->stream_index, argument_pair->sequence_command);
        town_event_state->dispatchState++;
        set_script_flag_bit(F_sbs01_pad19);
        return 1;
    }
    return 0;
}
