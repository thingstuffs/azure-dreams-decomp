#include "dungeon/monster/viper_frames.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/viper.h"


/* Updates directional motion and returns the entity to its tile when the timer expires. */
void update_viper_dash_motion(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *entity) {
    s16 timer;
    s32 tracked_entity;
    s32 direction;

    direction = (entity->movement_facing >> 9) & 7;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v = dir_step_x[direction] << 17;
        motion->velocity_y.v = dir_step_y[direction] << 17;
        action->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, tile, viper_frame_set);
            return;
        }
        if (tile->flags & SPRITE_OFFSCREEN) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        action->action_timer = timer;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case 1:
        motion->velocity_x.v -=
            dir_step_x[direction] << 14;
        motion->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (action->action_timer > 0) {
            action->action_timer = action->action_timer - 1;
        } else if (tile->flags & SPRITE_ANIM_DONE) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, tile, viper_frame_set);
            return;
        }
        action->action_timer = 8;
        action->action_phase++;
        return;

    case 2:
        timer = (action->action_timer);
        if (timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile->tile_x << 6;
            current_x = motion->x.w.i - 0x20;
            motion->velocity_x.v =
                ((target_x - current_x) << 15) / timer;
            target_y = tile->tile_y << 6;
            current_y = motion->y.w.i - 0x20;
            motion->velocity_y.v =
                ((target_y - current_y) << 15) /
                action->action_timer;
        }
        timer = action->action_timer - 1;
        action->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, tile->tile_x,
                      tile->tile_y);

        tracked_entity = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & 0x7FFFFFFF;
        }
        action->unk_8C.handler = viper_action_continuation_address;
        return;

    default:
        return;
    }
}
