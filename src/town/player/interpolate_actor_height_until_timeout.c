#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/player/position.h"

/* Advance interpolation toward the target and finish when the countdown expires. */
void interpolate_actor_height_until_timeout(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s32 target_pos;
    u16 ticks_left;

    resolve_collision_axis_order(motion);
    ticks_left = ((u16)player->timer) - 1;
    target_pos = player->move_target_z << 0x10;
    player->timer = ticks_left;
    if ((s16) ticks_left <= 0) {
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        motion->z.v = (s32) (player->move_target_z << 0x10);
        initialize_scene_action_record(player, motion, sprite);
        return;
    }
    motion->velocity_z.v =
        ((s32) (target_pos - motion->z.v) /
               (s16) ticks_left);
}
