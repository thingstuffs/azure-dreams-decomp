#include "dungeon/monster/troll/advance_actor_timed_tile_motion.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/troll.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates timed movement toward the entity's tile and selects the next behavior. */
void advance_actor_timed_tile_motion(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 actor_kind;
    s16 timer;
    s16 old_timer;
    s32 axis_pos;
    s32 axis_step;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_clamped_actor_value_delta(actor);
        body->action_timer = 6;
        body->action_phase++;
        if (actor->hp == 0) {
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            actor_kind = actor->carried_item.subtype;
            switch (actor_kind) {
            case TROLL_SWORD_THIRD:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_5);
                break;
            case TROLL_SWORD_FIRST:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_6);
                break;
            case TROLL_SWORD_SECOND:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_7);
                break;
            }
        } else {
            if ((sprite->flags & SPRITE_OFFSCREEN) == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        }
        break;
    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer = --body->action_timer;
        if (timer > 0) {
            transform->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 18;
            transform->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 18;
        } else if (timer == 0) {
            transform->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 18;
            transform->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 18;
            body->action_timer = 12;
            body->action_phase++;
        }
        break;
    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->hp == 0) {
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            actor_kind = actor->carried_item.subtype;
            switch (actor_kind) {
            case TROLL_SWORD_THIRD:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_5);
                break;
            case TROLL_SWORD_FIRST:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_6);
                break;
            case TROLL_SWORD_SECOND:
                begin_actor_display_action(body, transform, sprite, troll_frame_set_7);
                break;
            }
        } else {
            timer = body->action_timer;
            if (timer != 0) {
                axis_step = sprite->tile_x;
                axis_pos = transform->x.w.i;
                axis_step <<= 6;
                axis_pos -= TILE_SIZE / 2;
                axis_step -= axis_pos;
                axis_step = (axis_step << 16) / timer;
                axis_pos = transform->y.w.i;
                transform->velocity_x.v = axis_step;
                axis_pos -= TILE_SIZE / 2;
                axis_step = tile_origin(sprite->tile_y) - axis_pos;
                axis_step = (axis_step << 16) / body->action_timer;
                transform->velocity_y.v = axis_step;
            }

            old_timer = body->action_timer--;
            if (old_timer <= 0) {
                transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
                body->action_phase++;
            }
        }
        break;
    case ACTOR_RECOIL_RETURN_SETTLE:
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_troll_behavior;
        break;
    }
}
