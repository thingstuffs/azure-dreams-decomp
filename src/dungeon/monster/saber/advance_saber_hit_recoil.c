#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/*
 * Runs Saber's hit recoil: knocks it back along movement_facing, glides it to its tile, then clears the busy mark of
 * its pending display and restores its behavior handler. At zero HP the defeat starts instead.
 */
void update_saber_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;
    s16 timer;
    s16 timer_bits;
    ObjectNodeHeader *owner_node;

    state = body->action_phase;
    switch (state) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 12;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, saber_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        }
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer_bits = --body->action_timer;
        timer = timer_bits;
        if (timer >= 11) {
            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 20;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer >= 7) {
            position->velocity_x.v /= 4;
            position->velocity_y.v /= 4;
            return;
        }
        if (timer >= 2) {
            position->velocity_x.v = position->velocity_y.v = 0;
            return;
        }
        if (timer == 1) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer != 0) {
            return;
        }
        timer = 4;
        body->action_timer = timer;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, saber_defeat_direction_frames);
            return;
        }
        timer = body->action_timer;
        if (timer != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / timer;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        }
        timer_bits = body->action_timer--;
        if (timer_bits > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_RETURN_SETTLE:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == saber_hurt_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, saber_direction_frames, actor->creature.facing);
        }
        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = saber_behavior_entry;

        return;
    default:
        return;
    }
}
