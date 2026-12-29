#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/player/record.h"
#include "town/system.h"

/* Faces the player the way held on the pad, offset by the camera angle; facing is unchanged when no direction is
 * held. */
void store_input_angle(TownPlayerRecord *player) {
    s16 angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);

    if (angle != -1) {
        player->facing = angle;
    }
}
