#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/dreamin.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/dreamin_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Applies the HP change; at zero HP starts the defeat sequence, else knocks the actor after a short delay, eases it
 * onto its tile and resumes its actions. */
void update_dreamin_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 *direction_y;
    s16 *direction_x_table;
    s16 frames_left;
    s16 duration;
    s32 direction;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_DELAY_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, dreamin_hurt_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_DELAY_SETTLE;
            return;
        }
        body->action_timer = 12;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_RECOIL_DELAY_WAIT:
        body->action_timer--;
        if (body->action_timer != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, dreamin_hurt_direction_frames, actor->creature.facing);

        direction_x_table = dir_step_x;
        position->velocity_x.v =
            direction_x_table[direction] << 19;
        position->velocity_y.v =
            dir_step_y[direction] << 19;

        duration = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            duration = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = duration;

        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_DELAY_SLIDE:
        direction_x_table = dir_step_x;
        direction_y = &dir_step_y[direction];
        position->velocity_x.v -=
            direction_x_table[direction] << 16;
        position->velocity_y.v -= *direction_y << 16;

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
            begin_actor_defeat_with_frames(body, position, sprite, dreamin_hurt_direction_frames);
        } else {
            duration = 8;
            body->action_timer = duration;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_DELAY_SETTLE:
        frames_left = body->action_timer;
        if (frames_left != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) / frames_left;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_dreamin_turn;
        break;
    default:
        return;
    }
}
