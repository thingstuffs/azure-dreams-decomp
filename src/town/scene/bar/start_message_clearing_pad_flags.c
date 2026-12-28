#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/event/bar_messages.h"



/* Set F_sbs32_pad34, clear pad11 and pad12, make bar_event_message_script the default script and reserve town stream
 * 14. */
s32 start_message_clearing_pad_flags(void) {
    set_script_flag_sbs32_pad34();
    clear_script_flag_bit(F_sbs32_pad11);
    clear_script_flag_bit(F_sbs32_pad12);
    town_scene_root->position->default_script = bar_event_message_script;
    town_scene_root->services->town_seq_reserve(0xE, 0x200);
    return 0;
}
