#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/cherrl_outing_scene_data.h"


/* Run operation 0xFE5 and attach the outing default script to the state object. */
s32 clear_ghosh_flag_and_set_data(void) {
    TownResourceContext *root;
    TownPositionState *position;
    s32 *value;

    clear_script_flag_bit(F_gosh0000);
    root = town_scene_root;
    value = &cherrl_outing_ghosh_default_script;
    position = root->position;
    position->default_script = value;
    return 0;
}
