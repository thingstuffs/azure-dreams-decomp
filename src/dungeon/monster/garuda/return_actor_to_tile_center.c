#include "shared/actor_status_flags.h"
#include "dungeon/monster/garuda.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/garuda/direction_frames.h"


/* Applies backward motion, then returns the actor to its tile center or starts the next action. */
void return_actor_to_tile_center(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *entity, ActorRecord *actor) {
    s16 frames_left;
    s32 tracked_actor;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v =
            -dir_step_x[((actor->movement_facing) >> 9) & 7] << 15;
        motion->velocity_y.v =
            -dir_step_y[((actor->movement_facing) >> 9) & 7] << 15;
        action->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, garuda_zero_hp_display_frames);
            return;
        }
        if (entity->flags & SPRITE_OFFSCREEN) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            frames_left = 8;
        } else {
            frames_left = -1;
        }
        action->action_timer = frames_left;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

    /* fallthrough */
    case 1:
        motion->velocity_x.v +=
            dir_step_x[((actor->movement_facing) >> 9) & 7] << 10;
        motion->velocity_y.v +=
            dir_step_y[((actor->movement_facing) >> 9) & 7] << 10;
        if (action->action_timer > 0) {
            action->action_timer = action->action_timer - 1;
        } else if (entity->flags & SPRITE_ANIM_DONE) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, garuda_zero_hp_display_frames);
            return;
        } else {
            action->action_timer = 8;
            action->action_phase++;
        }
        return;

    case 2:
        frames_left = (action->action_timer);
        if (frames_left != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = entity->tile_x << 6;
            current_x = motion->x.w.i - 0x20;

            motion->velocity_x.v =
                ((target_x - current_x) << 15) / frames_left;
            target_y = entity->tile_y << 6;
            current_y = motion->y.w.i - 0x20;

            motion->velocity_y.v =
                ((target_y - current_y) << 15) /
                action->action_timer;
        }
        frames_left = action->action_timer - 1;
        action->action_timer = frames_left;
        if ((s32)(frames_left << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, entity->tile_x, entity->tile_y);

        tracked_actor = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_actor == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_actor & 0x7FFFFFFF;
        }
        action->unk_8C.handler = update_creature_animation_action;
        return;

    default:
        return;
    }
}
