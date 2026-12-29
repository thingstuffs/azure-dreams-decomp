#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/resource.h"
#include "sdk/libgte.h"
#include "town.h"
#include "town/player.h"
#include "town/system.h"

/*
 * Adds sine/cosine input acceleration scaled by 64 and limits the resulting vector to its previous
 * magnitude or 0x80000, whichever is larger.
 */
void accelerate_toward_input_with_speed_cap(ObjectPosition *motion) {
    s16 angle;
    s32 delta_x;
    s32 delta_y;
    s32 old_magnitude;
    s32 new_magnitude;

    angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);
    if (angle != -1) {
        delta_x = rsin(angle) << 6;
        delta_y = rcos(angle) << 6;
        old_magnitude = estimate_vector_length(motion->velocity_x.v, motion->velocity_y.v);
        if (old_magnitude < WORLD_UNITS(8)) {
            old_magnitude = WORLD_UNITS(8);
        }
        motion->velocity_x.v += delta_x;
        motion->velocity_y.v += delta_y;
        new_magnitude = estimate_vector_length(motion->velocity_x.v, motion->velocity_y.v);
        if (old_magnitude < new_magnitude) {
            motion->velocity_x.v = motion->velocity_x.v / ((new_magnitude + 0xFFF) / 0x1000) * (old_magnitude / 0x1000);
            motion->velocity_y.v = motion->velocity_y.v / ((new_magnitude + 0xFFF) / 0x1000) * (old_magnitude / 0x1000);
        }
    }
}
