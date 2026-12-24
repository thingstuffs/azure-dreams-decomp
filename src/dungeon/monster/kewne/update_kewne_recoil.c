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


/* Decays motion, then aligns the actor with its grid position. */
void update_kewne_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_coord;
    s32 center_offset;
    s16 motion_frames;
    s32 align_frames;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        body->action_phase++;
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, kewne_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        motion->velocity_x.v =
            (-dir_step_x[FACING_DIRECTION(actor->movement_facing)]) << 15;
        motion->velocity_y.v =
            (-dir_step_y[FACING_DIRECTION(actor->movement_facing)]) << 15;
        motion_frames = -1;
        if (actor->flags1C & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) {
            motion_frames = 8;
        }
        body->action_timer = motion_frames;


    /* fallthrough */
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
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
            begin_actor_display_action(body, motion, sprite, kewne_defeat_direction_frames);
            return;
        }
        motion_frames = 8;
        body->action_timer = motion_frames; body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        align_frames = body->action_timer;
        if (align_frames != 0) {
            tile_coord = sprite->tile_x;
            tile_coord <<= 6;
            center_offset = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((tile_coord - center_offset) << 15) /
                                   align_frames;
            center_offset = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - center_offset) << 15) /
                                    body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_actor_animation_and_behavior;
        return;

    default:
        return;
    }
}
