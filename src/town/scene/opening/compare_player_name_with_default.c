#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/service.h"

s32 compare_player_name_with_default(void) {
    return town_scene_root->services->strcmp(birth_default_player_name,
                                             town_scene_root->town_state->player_name);
}
