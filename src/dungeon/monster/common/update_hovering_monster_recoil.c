#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kid.h"
#include "dungeon/monster/kid_frames.h"

#include "shared/gpu_packets.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/* The monster takes a hit: applies the HP change, makes it slide and returns it to hovering on its tile, or starts
 * its defeat at zero HP. */
void update_hovering_monster_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    s16 flight_timer;
    s32 direction;

    direction = FACING_DIRECTION(actor->creature.movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, kid_defeat_direction_frames);
            return;
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        motion->velocity_x.v = dir_step_x[direction] << 18;
        motion->velocity_y.v = dir_step_y[direction] << 18;
        motion->velocity_z.v = WORLD_UNITS(4);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_phase++;

        flight_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            flight_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = flight_timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
        return;

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, kid_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        motion->velocity_z.v = WORLD_UNITS(-2);
        if (body->action_timer != 0) {
            s32 tile_delta;
            s32 position;

            tile_delta = sprite->tile_x << TILE_SHIFT;
            position = motion->x.w.i;
            position -= TILE_SIZE / 2;
            tile_delta -= position;
            tile_delta <<= 15;
            motion->velocity_x.v = tile_delta >> 1;
            tile_delta = sprite->tile_y << TILE_SHIFT;
            position = motion->y.w.i;
            position -= TILE_SIZE / 2;
            tile_delta -= position;
            tile_delta <<= 15;
            motion->velocity_y.v = tile_delta >> 1;
            motion->velocity_x.v += motion->velocity_x.v >> 1;
            motion->velocity_y.v += motion->velocity_y.v >> 1;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        body->height_offset.value = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        actor->creature.state_flags |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, kid_alt_direction_frames, actor->creature.facing);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_kid_turn;
        return;

    default:
        return;
    }
}
