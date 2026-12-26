#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"



/* Sets the town owner's data pointer and invokes a town callback if the 0x939 check returns zero. */
s32 set_town_pointer_town_callback(void) {
    TownResourceContext *town;
    TownPositionState *townOwner;
    TownServiceTable *callbackTable;
    int (*callback)();

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad15) != 0) {
        return 1;
    }

    town = town_scene_root;
    townOwner = town->position;
    townOwner->default_script = bar_pad15_clear_default_script;
    callbackTable = town->services;
    callback = callbackTable->town_seq_reserve;
    callback(0xF, 0x200);
    return 0;
}
