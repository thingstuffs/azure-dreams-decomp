#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/cherrl_outing_scene_data.h"


/* Run operation 0xFE5 and attach D_80017D64 to the state object. */
s32 clear_ghosh_flag_and_set_data(void) {
    Rec_D_80016000 *root;
    TownPositionState *position;
    s32 *value;

    clear_script_flag_bit(F_gosh0000);
    root = town_scene_root;
    value = &D_80017D64;
    position = root->position;
    position->default_script = value;
    return 0;
}
