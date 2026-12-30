#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Kewne takes a hit: applies the HP change, knocks it back and returns it to its tile, or starts its defeat at zero
 * HP. */
void update_kewne_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 motion_frames;
    s32 align_frames;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        body->action_phase++;
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, kewne_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        position->velocity_x.v =
            (-dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)]) << 15;
        position->velocity_y.v =
            (-dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)]) << 15;
        motion_frames = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) {
            motion_frames = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = motion_frames;

    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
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
            begin_actor_defeat_with_frames(body, position, sprite, kewne_defeat_direction_frames);
            return;
        }
        motion_frames = 8;
        body->action_timer = motion_frames;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        align_frames = body->action_timer;
        if (align_frames != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) / align_frames;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) / body->action_timer;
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
        body->action_callback.handler = update_kewne_turn;
        return;

    default:
        return;
    }
}
