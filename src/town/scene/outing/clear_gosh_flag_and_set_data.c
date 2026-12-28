#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/cherrl_outing_scene_data.h"


/* Clear F_gosh0000 and make cherrl_outing_ghosh_default_script the scene's default script. */
s32 clear_ghosh_flag_and_set_cherrl_outing_script(void) {
    TownResourceContext *root;

    clear_script_flag_bit(F_gosh0000);
    root = town_scene_root;
    root->position->default_script = &cherrl_outing_ghosh_default_script;
    return 0;
}
