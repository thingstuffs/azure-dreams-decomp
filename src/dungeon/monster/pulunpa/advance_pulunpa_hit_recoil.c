#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_direction_frames.h"


/* Slows directional motion, returns the entity to its tile, and switches behavior. */
void advance_pulunpa_hit_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s32 mark_value;
    s32 tracked_entity;
    s32 signed_timer;

    mark_value = 1;
    switch (body->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v =
            dir_step_x[(entity->movement_facing >> 9) & 7] << 19;
        motion->velocity_y.v =
            dir_step_y[(entity->movement_facing >> 9) & 7] << 19;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if (body->unk_A4.bytes[3] != 0) {
                begin_actor_display_action(body, motion, sprite, pulunpa_alternate_recoil_frames);
                if (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0) {
                    u8 *mark_base;

                    mark_base = ((u8 *)dungeon_actor_ring_anchor);
                    mark_base += body->tail.scratch.pulunpa.recalled_slot_plus_one;
                    mark_base[0xF9] = mark_value;
                }
                return;
            }
            begin_actor_display_action(body, motion, sprite, pulunpa_default_recoil_frames);
            return;
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = 2;
            return;
        }
        signed_timer =
            (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) ? 8 : -1;
        body->action_timer = signed_timer;
                        /* fall through */

    case 1:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

        if (body->action_timer > 0) {
            body->action_timer = body->action_timer - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if (body->unk_A4.bytes[3] != 0) {
                begin_actor_display_action(body, motion, sprite, pulunpa_alternate_recoil_frames);
                if (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0) {
                    u8 *mark_base;

                    mark_base = ((u8 *)dungeon_actor_ring_anchor);
                    mark_base += body->tail.scratch.pulunpa.recalled_slot_plus_one;
                    mark_base[0xF9] = 1;
                }
                return;
            }
            begin_actor_display_action(body, motion, sprite, pulunpa_default_recoil_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case 2:
    {
        s32 x_step;
        s32 y_distance;
        s32 position_offset;
        s16 frames_left;
        u16 next_timer;

        frames_left = (body->action_timer);
        if (frames_left > 0) {
            x_step = sprite->tile_x << 6;
            position_offset = motion->x.w.i - 0x20;
            x_step = (x_step - position_offset) << 16;
            x_step = x_step / frames_left;
            position_offset = motion->y.w.i - 0x20;
            motion->velocity_x.v = x_step;
            y_distance = (sprite->tile_y << 6) - position_offset;
            motion->velocity_y.v =
                (y_distance << 16) / body->action_timer;
        }

        next_timer = body->action_timer - 1;
        body->action_timer = next_timer;
        if ((s32)(next_timer << 16) > 0) {
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_entity = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & 0x7FFFFFFF;
        }
        if (body->unk_A4.bytes[3] != 0) {
            body->unk_8C.handler = pulunpa_variant_action_address;
        } else {
            body->unk_8C.handler = pulunpa_action_resume_address;
        }
        return;
    }

    default:
        return;
    }
}
