#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"



/* Sets the town owner's data pointer and invokes a town callback if the 0x939 check returns zero. */
s32 set_town_pointer_town_callback(void) {
    Rec_D_80016000 *town;
    TownPositionState *townOwner;
    TownServiceTable *callbackTable;
    int (*callback)();

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad15) != 0) {
        return 1;
    }

    town = town_scene_root;
    townOwner = town->position;
    townOwner->default_script = D_8001C921;
    callbackTable = town->services;
    callback = callbackTable->callback_2F8;
    callback(0xF, 0x200);
    return 0;
}
