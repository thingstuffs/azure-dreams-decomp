#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/state_update_g00548.h"




/* Compute half the offset to the target, then snap to it and advance state when the timer expires. */
void move_player_halfway_to_target(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite)
{
    u16 timer;
    IntVector3 *target;

    target = &player_halfway_target;
    position->velocity_x.v = (target->x - position->x.v) / 2;
    position->velocity_y.v = (target->y - position->y.v) / 2;
    position->velocity_z.v = (target->z - position->z.v) / 2;

    timer = ((u16)player->timer) - 1;
    player->timer = timer;
    if ((s16)timer < 0) {
        position->x.v = target->x;
        position->y.v = target->y;
        position->z.v = target->z;
        clear_object_velocity(position);

        player->move_target_x = ((u16)position->x.w.i);
        player->move_target_y = ((u16)position->y.w.i);
        dispatch_selected_entry_if_nonzero(town_scene_record_handlers, player, sprite);

        player->sub_callback = update_player_global_state;
        player->facing = 0x400;
    }
}
