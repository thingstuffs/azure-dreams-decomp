#include "common.h"
#include "dungeon/monster/maximum_frames.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"

#include "dungeon/monster/maximum.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Runs Maximum's recoil from a hit: applies the pending HP change, slides Maximum along and returns it to its tile;
 * at 0 HP starts its defeat. */
void update_maximum_recoil(ActorRecord *body, ObjectPosition *position,
                           SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 direction;
    s32 state;
    s32 move_ticks;

    timer = (u16)body->action_timer - 1;
    direction = FACING_DIRECTION(actor->creature.movement_facing);
    state = body->action_phase;
    body->action_timer = timer;

    switch (state) {
    case ACTOR_RECOIL_DELAY_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 2;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            body->action_timer = 0;
            begin_actor_defeat_with_frames(body, position, sprite, maximum_defeat_direction_frames);
            return;
        }
        if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
            body->action_phase = ACTOR_RECOIL_DELAY_SETTLE;
            return;
        }
                        /* fall through */
    case ACTOR_RECOIL_DELAY_WAIT:
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = dir_step_x[direction] << 18;
        position->velocity_y.v = dir_step_y[direction] << 18;
        move_ticks = 5;
        if ((actor->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) != 0) {
            move_ticks = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = move_ticks;
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
        body->action_phase++;
        break;
    case ACTOR_RECOIL_DELAY_SLIDE:
        position->velocity_x.v -= dir_step_x[direction] << 15;
        position->velocity_y.v -= dir_step_y[direction] << 15;
        if (body->action_timer != 0) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, maximum_defeat_direction_frames);
            return;
        }
        body->action_timer = 4;
        body->action_phase++;
        break;
    case ACTOR_RECOIL_DELAY_SETTLE:
        if (timer != 0) {
            s32 target_x;
            s32 origin_x;
            s32 target_y;
            s32 origin_y;

            target_x = tile_origin(sprite->tile_x);
            origin_x = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = (target_x - origin_x) << 15;
            target_y = tile_origin(sprite->tile_y);
            origin_y = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v = (target_y - origin_y) << 15;
            if (body->action_timer > 0) {
                return;
            }
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = dispatch_monster_actions_without_special;
        break;
    }
}
