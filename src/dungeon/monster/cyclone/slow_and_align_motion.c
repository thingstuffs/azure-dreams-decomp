#include "shared/actor_status_flags.h"
#include "dungeon/monster/cyclone.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"


/* Slows directional motion, then aligns the entity to its tile and finishes the motion state. */
void slow_and_align_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 frames_left;
    s32 velocity_or_entity;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 19;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 19;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, cyclone_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        frames_left = -1;
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            frames_left = 8;
        }
        body->action_timer = frames_left;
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
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, cyclone_defeat_direction_frames);
            return;
        } else {
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
    case ACTOR_RECOIL_SETTLE:
        frames_left = body->action_timer;
        if (frames_left > 0) {
            s32 tile_coord;
            s32 coord_offset;

            tile_coord = sprite->tile_x << 6;
            coord_offset = motion->x.w.i;
            coord_offset -= TILE_SIZE / 2;
            motion->velocity_x.v = ((tile_coord - coord_offset) << 16) / frames_left;

            coord_offset = motion->y.w.i;
            coord_offset -= TILE_SIZE / 2;
            tile_coord = sprite->tile_y << 6;
            motion->velocity_y.v =
                ((tile_coord - coord_offset) << 16) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
            sprite->tile_y);

        velocity_or_entity = (s32)g_dungeon_status.pending_display_owner;
        if (velocity_or_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = velocity_or_entity & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = dispatch_cyclone_actions;
    /* fallthrough */
    default:
        return;
    }
}
