#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"


#include "dungeon/data.h"
#include "dungeon/monster/battnel.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/* Apply directional movement, slow it down, and return the actor to its tile center. */
void update_battnel_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s16 *x_steps;
    s16 *y_step;
    s32 direction;
    s32 velocity_x;
    s32 velocity_y;
    s32 target_x;
    s32 offset_x;
    s32 target_y;
    s32 offset_y;
    s32 actor_ref;

    direction = FACING_DIRECTION(actor->movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        x_steps = dir_step_x;
        motion->velocity_x.v =
            x_steps[direction] << 0x12;
        motion->velocity_y.v =
            dir_step_y[direction] << 0x12;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, battnel_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        timer = -1;
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        }
        body->action_timer = timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        x_steps = dir_step_x;
        y_step = &dir_step_y[direction];
        motion->velocity_x.v -=
            x_steps[direction] << 0xF;
        motion->velocity_y.v -= *y_step << 0xF;

        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, battnel_defeat_direction_frames);
            return;
        }
        body->action_timer = 4;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            target_x = sprite->tile_x << 6;
            offset_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = (target_x - offset_x) << 0x10 >> 1;
            target_y = sprite->tile_y << 6;
            offset_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = (target_y - offset_y) << 0x10 >> 1;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        sprite->frameTable = battnel_direction_frames;
        select_sprite_entry(sprite,
            battnel_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        actor_ref = (s32)g_dungeon_status.pending_display_owner;
        if (actor_ref == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = actor_ref & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = battnel_action_resume_address;
        return;

    default:
        return;
    }
}
