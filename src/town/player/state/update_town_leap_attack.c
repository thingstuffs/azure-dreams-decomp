#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/data.h"

#include "town/player/sprite_frames_by_mode_and_view_angle.h"

/* The attack with a leap: follows attack_leap_z_offsets while the timer is at least 15, changes frames at 19, 15 and
 * 12, then starts height interpolation. */
void update_town_leap_attack(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    s32 target_position;

    resolve_collision_axis_order(position);
    if (player->timer >= 15) {
        target_position = (player->move_target_z +
                   attack_leap_z_offsets[21 - player->timer]) << 16;
    } else {
        target_position = player->move_target_z << 16;
    }

    if (player->timer == 19)
        dispatch_selected_entry_if_nonzero(attack_direction_frames, player, sprite);
    if (player->timer == 15)
        dispatch_selected_entry_if_nonzero(attack_second_phase_direction_frames, player, sprite);
    if (player->timer == 12)
        dispatch_selected_entry_if_nonzero(attack_third_phase_direction_frames, player, sprite);
    if (--player->timer <= 0) {
        position->velocity_x.v = 0;
        position->velocity_y.v = 0;
        position->velocity_z.v = 0;
        init_height_interpolation_action(player, position, sprite);
        return;
    }
    position->velocity_z.v = target_position - position->z.v;
}
