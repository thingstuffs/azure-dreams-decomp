#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/grineut.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"




/* Updates directional movement and settles the actor at its tile center. */
void settle_directional_actor_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 state;
    s32 direction;
    s16 timer;
    s32 tracked_actor;

    direction = (actor->movement_facing >> 9) & 7;
    state = body->action_phase;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v = dir_step_x[direction] << 18;
        motion->velocity_y.v = dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(body, motion, sprite, grineut_slot_c_defeat_direction_frames);
            return;
        }
        if (sprite->flags & 0x8000) {
            body->action_timer = 0;
            body->action_phase = 3;
            return;
        }

        if ((actor->flags1C) & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

    case 1:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;

        if (body->action_timer > 0) {
            body->action_timer = body->action_timer - 1;
        } else if (sprite->flags & 0x6000) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(body, motion, sprite, grineut_slot_c_defeat_direction_frames);
            return;
        } else {
            sprite->frameTable = grineut_frame_set_9;
            select_sprite_entry(
                sprite,
                grineut_frame_set_9[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            body->action_phase++;
            return;
        }

    case 2:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;
        if (!(sprite->flags & 0x6000)) {
            return;
        }

        sprite->frameTable = grineut_frame_set_9;
        select_sprite_entry(
            sprite,
            grineut_frame_set_9[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        body->action_timer = 8;
        body->action_phase++;
        return;

    case 3:
        timer = (body->action_timer);
        if (timer != 0) {
            s32 target_coord;
            s32 current_coord;
            s32 target_coord_2;
            s32 current_coord_2;

            target_coord = sprite->tile_x << 6;
            current_coord = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_coord - current_coord) << 15) / timer;
            target_coord_2 = sprite->tile_y << 6;
            current_coord_2 = motion->y.w.i - 0x20;
            motion->velocity_y.v =
                ((target_coord_2 - current_coord_2) << 15) / body->action_timer;
        }

        timer = body->action_timer - 1;
        body->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->x.v = ((sprite->tile_x << 6) + 0x20) << 16;
        motion->y.v = ((sprite->tile_y << 6) + 0x20) << 16;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_actor = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_actor == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_actor & 0x7FFFFFFF;
        }
        body->unk_8C.byte_ptr = &grineut_slot_c_action_callback;

        return;
    default:
        return;
    }
}
