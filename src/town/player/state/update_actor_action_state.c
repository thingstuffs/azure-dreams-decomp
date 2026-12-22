#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/data.h"

#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"

/* Updates countdown-driven motion and invokes callbacks at selected ticks. */
void update_actor_action_state(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s32 target_position;

    resolve_collision_axis_order(motion);
    if (player->timer >= 15) {
        target_position = (s32)((u32)(player->move_target_z +
                   timed_actor_action_z_offsets[21 - player->timer]) << 16);
    } else {
        target_position = (s32)((u32)player->move_target_z << 16);
    }


    if (player->timer == 19)
        dispatch_selected_entry_if_nonzero(timed_scene_handler_entries, player, sprite);
    if (player->timer == 15)
        dispatch_selected_entry_if_nonzero(timed_action_15_handler_entries, player, sprite);
    if (player->timer == 12)
        dispatch_selected_entry_if_nonzero(timed_action_12_handler_entries, player, sprite);
    if ((s32)(s16)((u32)(u16)(s16)--player->timer) <= 0) {
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        init_height_interpolation_action(player, motion, sprite);
        return;
    }
    motion->velocity_z.v = target_position - motion->z.v;
}
