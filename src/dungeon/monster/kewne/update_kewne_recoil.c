#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne.h"
#include "shared/actor_status_flags.h"


/* Decays motion, then aligns the actor with its grid position. */
void update_kewne_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;
    s32 tile_coord;
    s32 center_offset;
    s16 motion_frames;
    s32 align_frames;
    s16 next_frames;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        action->action_phase = action->action_phase + 1;
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, sprite, kewne_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        motion->velocity_x.v =
            (-dir_step_x[(actor->movement_facing >> 9) & 7]) << 15;
        motion->velocity_y.v =
            (-dir_step_y[(actor->movement_facing >> 9) & 7]) << 15;
        motion_frames = -1;
        if (actor->flags1C & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) {
            motion_frames = 8;
        }
        action->action_timer = motion_frames;


    /* fallthrough */
    case 1:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        if (action->action_timer > 0) {
            next_frames = action->action_timer - 1;
            action->action_timer = next_frames;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, sprite, kewne_defeat_direction_frames);
            return;
        }
        state = action->action_phase;
        motion_frames = 8;
        action->action_timer = motion_frames;
        action->action_phase = state + 1;
        return;

    case 2:
        align_frames = action->action_timer;
        if (align_frames != 0) {
            tile_coord = sprite->tile_x;
            tile_coord <<= 6;
            center_offset = motion->x.w.i - 0x20;

            motion->velocity_x.v = ((tile_coord - center_offset) << 15) /
                                   align_frames;
            center_offset = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((((sprite->tile_y) << 6) - center_offset) << 15) /
                                    action->action_timer;
        }
        next_frames = action->action_timer - 1;
        action->action_timer = next_frames;
        if ((next_frames << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
        }
        action->unk_8C.handler = kewne_action_resume_address;
        return;

    default:
        return;
    }
}
