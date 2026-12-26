#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"
#include "town/player/state.h"

/* Set state 1, invoke handler 0x632, and run the follow-up handler. */
void enter_dispatch_mode_one_with_pad_flags(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    scene_dispatch_mode_index = 1;
    set_script_flag_bit(F_sbs14_pad14);
    set_selected_entry_state_3();
}
