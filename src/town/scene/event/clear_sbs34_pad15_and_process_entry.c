#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "modules/town_ovl_3fe0d0_p00.h"

/* Calls the setup handler with 0x98F, then forwards the arguments. */
void clear_sbs34_pad15_and_process_entry(TownObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(F_sbs34_pad15);
    process_checked_entry(set, entry_index);
}
