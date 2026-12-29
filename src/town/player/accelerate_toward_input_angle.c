#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/system.h"

/* Passes the valid shared angle, fixed value 0x120000, and context to accelerate_toward_angle_capped. */
void accelerate_toward_input_angle(ObjectPosition *position)
{
    s16 angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);

    if (angle != -1) {
        accelerate_toward_angle_capped(angle, WORLD_UNITS(18), position);
    }
}
