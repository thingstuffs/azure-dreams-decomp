#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"





/* Calls a scene service, then returns 1 if the scene's X position is within 988 to 996. */
s32 is_scene_x_in_event_range(void) {
    s32 x;

    town_scene_root->services->player_now_pos_get(0);
    x =
        town_scene_root->position->variables[TOWN_VAR_X];
    return x >= 0x3E0 ? x < 0x3E5 : x >= 0x3DC;
}
