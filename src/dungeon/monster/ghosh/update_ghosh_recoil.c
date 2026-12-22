#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"

#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"

/* Updates timed movement, returns the entity to its tile, and restores its animation. */
/* Applies Ghosh's pending HP change, animates damped recoil, then recenters it and updates its action
 * state. */
void update_ghosh_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *actor) {
    s32 state;
    s16 timer;
    s16 next_timer;
    u16 timer_bits;
    s32 facing;
    u8 *current_frames;
    s32 timer_ending;
    s32 velocity_x;
    s32 velocity_y;
    s32 tile_x;
    s32 offset_x;
    s32 tile_y;
    s32 offset_y;
    u8 final_state;
    s32 state_bits;
    u16 saved_timer;
    s32 shifted_timer;
    u8 *anim_table;

    state = body->action_phase;
    switch (state) {
    case 0:
        apply_clamped_actor_value_delta(actor);
        body->action_timer = 12;
        body->action_phase = (u8)(body->action_phase + 1);
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if (body->tail.scratch.ghosh.progress.parts.mode != 0) {
                body->action_phase = 0;
                body->unk_8C.handler = ghosh_action_resume_address;
                return;
            }
            body->action_phase = 0;
            begin_actor_display_action(body, motion, sprite, ghosh_defeat_direction_frames);
            return;
        }
        final_state = 3;
        if (!(sprite->flags & 0x8000)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase = final_state;
        return;

    case 1:
        timer_bits = body->action_timer;
        timer_bits--;
        body->action_timer = timer_bits;
        timer = (s16)timer_bits;
        if (timer >= 11) {
            motion->velocity_x.v =
            dir_step_x[(actor->movement_facing >> 9) & 7] << 20;
            motion->velocity_y.v =
            dir_step_y[(actor->movement_facing >> 9) & 7] << 20;
            sprite->flags |= 0x800;
            return;
        }
        if (timer >= 7) {
            velocity_x = motion->velocity_x.v;
            if (velocity_x < 0) {
                velocity_x += 3;
            }
            velocity_y = motion->velocity_y.v;
            motion->velocity_x.v = velocity_x >> 2;
            motion->velocity_y.v = (velocity_y / 4);
            return;
        }
        timer_ending = timer < 2;
        if (!timer_ending) {
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            return;
        }
        if (timer == state) {
            sprite->flags &= 0xF7FF;
            return;
        }
        if (timer != 0) {
            return;
        }
        timer = 4;
        state_bits = body->action_phase;
        body->action_timer = timer;
        body->action_phase = (u8)(state_bits + 1);
        return;
    case 2:
        timer = (body->action_timer);
        if (timer != 0) {
            tile_x = sprite->tile_x << 6;
            offset_x = motion->x.w.i - 32;
            motion->velocity_x.v = ((tile_x - offset_x) << 16) / timer;
            tile_y = sprite->tile_y << 6;
            offset_y = motion->y.w.i - 32;
            motion->velocity_y.v =
            ((tile_y - offset_y) << 16) / body->action_timer;
        }
        saved_timer = body->action_timer;
        next_timer = (s16)(saved_timer - 1);
        shifted_timer = (s32)saved_timer << 16;
        body->action_timer = next_timer;
        if (shifted_timer > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        state_bits = body->action_phase;
        body->action_phase = (u8)(state_bits + 1);
        return;

    case 3:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if (body->tail.scratch.ghosh.progress.parts.mode == 0) {
                body->action_phase = 0;
                begin_actor_display_action(body, motion, sprite, ghosh_defeat_direction_frames);
                return;
            } else {
                ActorActionHandler resume = ghosh_action_resume_address;
                body->action_phase = 0;
                body->unk_8C.handler = resume;
                return;
            }
        }
        current_frames = sprite->frameTable;
        if (current_frames == ghosh_ready_action_frames) {
            if (body->tail.scratch.ghosh.phase == 0) {
                anim_table = ghosh_frame_set_3;
            } else {
                anim_table = ghosh_frame_set_4;
            }
            if (current_frames != anim_table) {
                sprite->frameTable = anim_table;
                facing = g_game_work.view.camera_rotation.parts.viewAngle + actor->facing;
                select_sprite_entry(sprite, *(u8 *)((u32)(((facing + 0x100) >> 9) & 7) + (unsigned long)anim_table), 0); /* BYTES: the integer sum keeps the addu operand order; table index spellings swap it (bytes-20261221-m24) */
            }
        }
        if ((g_dungeon_status.pending_display_owner) == NODE_HEADER(actor)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
        }
        body->unk_8C.handler = ghosh_action_resume_address;
        return;
    }
}
