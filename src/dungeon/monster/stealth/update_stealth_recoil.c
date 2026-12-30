#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/stealth.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Stealth takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at
 * zero HP. */
void update_stealth_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 return_timer;
    s16 initial_timer;
    s32 velocity_y;
    s32 direction;
    s32 velocity_x;
    s32 target_x;
    s32 origin_x;
    s32 target_y;
    s32 origin_y;
    u8 state;

    state = body->action_phase;
    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (state) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[direction] << 16;
        position->velocity_y.v =
            dir_step_y[direction] << 16;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, stealth_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        initial_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            initial_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = initial_timer;

        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - (velocity_x / 4);

        velocity_y = position->velocity_y.v;
        position->velocity_y.v = velocity_y - (velocity_y / 4);

    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -=
            dir_step_x[direction] << 13;
        position->velocity_y.v -=
            dir_step_y[direction] << 13;

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, stealth_defeat_direction_frames);
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_SETTLE:
        return_timer = body->action_timer;
        if (return_timer != 0) {
            target_x = tile_origin(sprite->tile_x);
            origin_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v =
                ((target_x - origin_x) << 15) / return_timer;
            target_y = tile_origin(sprite->tile_y);
            origin_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((target_y - origin_y) << 15) /
                body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = dispatch_monster_actions_with_special;

        return;
    default:
        return;
    }
}
