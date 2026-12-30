#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/picket_frames.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/actor_action.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/picket.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Picket takes a hit: applies the HP change, makes it slide and returns it to its tile, or starts its defeat at zero
 * HP. */
void update_picket_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 *direction_y;
    s32 direction;
    ObjectNodeHeader *owner_node;
    s16 *directions_x;
    s16 ticks_left;
    s32 phase;
    u16 duration;

    ticks_left = (u16)body->action_timer - 1;
    direction = FACING_DIRECTION(actor->creature.movement_facing);
    phase = body->action_phase;
    body->action_timer = ticks_left;
    switch (phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        directions_x = dir_step_x;
        position->velocity_x.v =
            directions_x[direction] << 18;
        position->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, picket_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        duration = RECOIL_PICKET_TICKS;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            duration = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = duration;

        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
                        /* fall through */
    case ACTOR_RECOIL_SLIDE:
        directions_x = dir_step_x;
        direction_y = dir_step_y + direction;
        position->velocity_x.v -=
            directions_x[direction] << 14;
        position->velocity_y.v -= *direction_y << 14;

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, picket_defeat_direction_frames);
        } else {
            body->action_timer = 6;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        if (ticks_left != 0) {
            position->velocity_x.v = distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16 >> 1;
            position->velocity_y.v = distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16 >> 1;

            if (body->action_timer > 0) {
                return;
            }
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_picket_turn;
        break;
    default:
        return;
    }
}
