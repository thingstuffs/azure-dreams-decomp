#include "common.h"
#include "shared/game_work.h"
#include "town/person.h"


/* Returns 1 when the sprite should be flipped: the camera-relative heading, rounded to one of `divisions` sectors,
 * lies past half of them. Returns 0 for fewer than two divisions. */
s16 check_heading_needs_sprite_flip(s32 angle, s16 divisions) {
    GameWork *angle_data;
    s16 step;
    s32 shifted_divisions;
    s32 division_count;
    s32 distance;
    s16 result;
    s16 full_turn;

    angle_data = &g_game_work;
    shifted_divisions = divisions << 16;
    division_count = shifted_divisions >> 16;
    result = division_count < 2;
    if (result) {
        return 0;
    }

    full_turn = 0x1000;
    step = full_turn / division_count;
    distance = (angle_data->view.camera_rotation.parts.viewAngle + (step / 2) - angle) & ANGLE_MASK;
    distance /= step;
    result = (division_count / 2) < distance;
    return result;
}
