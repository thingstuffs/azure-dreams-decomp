#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Updates staged motion and snaps to the target tile when the countdown ends. */
void advance_staged_motion_and_snap_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 ticks_left;
    s32 target_pos;
    s32 current_pos;
    s32 active_flag;
    s32 state;

    state = body->action_phase;
    active_flag = 1;
    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        body->action_phase++;
        if (actor->hp == 0) {
            actor->hp = active_flag;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        motion->velocity_x.v = (-(dir_step_x[FACING_DIRECTION(actor->movement_facing)])) << 0xF;
        motion->velocity_y.v = (-(dir_step_y[FACING_DIRECTION(actor->movement_facing)])) << 0xF;
        body->action_timer = 8;
    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v += (dir_step_x[FACING_DIRECTION(actor->movement_facing)]) << 0xA;
        motion->velocity_y.v += (dir_step_y[FACING_DIRECTION(actor->movement_facing)]) << 0xA;
        body->action_timer--;
        if (body->action_timer <= 0) {
            if (actor->hp == 0) {
                actor->hp = 1;
            }
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        ticks_left = body->action_timer;
        if (ticks_left != 0) {
            target_pos = sprite->tile_x << 6;
            current_pos = motion->x.w.i;
            current_pos -= TILE_SIZE / 2;
            motion->velocity_x.v = ((target_pos - current_pos) << 0xF) / ticks_left;
            target_pos = sprite->tile_y << 6;
            current_pos = motion->y.w.i;
            current_pos -= TILE_SIZE / 2;
            motion->velocity_y.v = ((target_pos - current_pos) << 0xF) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
                body->action_callback.handler = dispatch_kewne_uncached_actions;
            } else {
                body->action_callback.handler = dispatch_kewne_uncached_actions;
            }
        }
        return;
    default:
        return;
    }
}
