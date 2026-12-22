#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/player/record.h"

/* Stores the valid shared angle in the record at offset 0x10. */
void store_input_angle(TownPlayerRecord *record_arg) {
    TownPlayerRecord *record = record_arg;

    s16 angle = input_angle_with_offset(g_game_work.buttons, g_game_work.view.camera_rotation.parts.viewAngle);

    if (angle != -1) {
        record->facing = angle;
    }
}
