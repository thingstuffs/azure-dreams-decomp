#include "script_symbols.h"
#include "shared/town_root.h"
#include "town/scene/script_hooks.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/service.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Set F_sbs11_pad31 and F_sbs11_pad28, copy pad32 to pad33, reset the town sound state and change maps. */
void set_sbs11_flags_and_change_map(void) {
    TownResourceContext **root = &town_scene_root;
    TownServiceTable *dispatch;

    set_script_flag_bit(F_sbs11_pad31);
    set_script_flag_bit(F_sbs11_pad28);
    mirror_sbs11_pad32_flag();

    dispatch = (*root)->services;
    dispatch->town_sd_se_load_init(0);

    dispatch = (*root)->services;
    dispatch->change_map(&sbs11_pad29_map_change);
}
