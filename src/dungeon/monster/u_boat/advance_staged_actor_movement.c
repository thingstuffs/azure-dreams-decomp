#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "sdk/libc.h"
#include "dungeon/data.h"

#include "dungeon/monster/u_boat.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/shade.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"



/* ActorRecord.action_phase of the attack. */
enum UBoatAttackPhase {
    U_BOAT_ATTACK_BEGIN = 0, /* set the ticks; off screen do the damage at once and go to RETURN */
    U_BOAT_ATTACK_PAUSE = 1, /* wait three ticks, then start backwards; off screen go on at once */
    U_BOAT_ATTACK_CHARGE = 2, /* draw back, then rush forward with a spray */
    U_BOAT_ATTACK_STRIKE = 3, /* do the damage */
    U_BOAT_ATTACK_HOLD = 4, /* wait three ticks; off screen go on at once */
    U_BOAT_ATTACK_RETURN = 5, /* glide to the tile centre, spend MP, give control back */
};

/* Updates a staged movement animation and returns the entity to its tile center. */
/* Animates U-Boat's backward windup and forward strike, emits directional particles, applies damage, and
 * spends MP after returning. */
void update_u_boat_charge_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {

    switch (body->action_phase) {

    case U_BOAT_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            u8 *animation_ids;

            body->action_phase = U_BOAT_ATTACK_RETURN;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);

            animation_ids = uboat_default_frames;
            SELECT_VIEW_FRAMES(sprite, animation_ids, actor->creature.facing);
            if (body->tail.scratch.u_boat.state != 0) {
                return;
            }
            create_owner_linked_directional_object(body, motion, sprite);
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_timer = 2;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;

    case U_BOAT_ATTACK_PAUSE:
    {
        s16 *direction_x;
        s16 *direction_y;
        u16 timer;

        timer = body->action_timer--;
        if ((s16)timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

        body->action_timer = 0x12;
        direction_x = dir_step_x;
        body->action_phase++;
        direction_y = dir_step_y;
        motion->velocity_x.v =
            -direction_x[FACING_DIRECTION(actor->creature.facing)] << 18;
        motion->velocity_y.v =
            -direction_y[FACING_DIRECTION(actor->creature.facing)] << 18;
        return;
    }

    case U_BOAT_ATTACK_CHARGE:
    {
        s16 *direction_x;
        s16 *direction_y;
        s8 entity_kind;
        u16 timer;

        if (body->action_timer == 0xB) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
        }

        if (body->action_timer == 8) {
            u8 *animation_ids;

            animation_ids = uboat_attack_charge_frames;
            sprite->frameTable = animation_ids;
            select_sprite_entry(sprite,
                animation_ids[VIEW_DIRECTION(actor->creature.facing)],
                1);

            direction_x = dir_step_x;
            direction_y = dir_step_y;
            motion->velocity_x.v =
                direction_x[FACING_DIRECTION(actor->creature.facing)] << 19;
            motion->velocity_y.v =
                direction_y[FACING_DIRECTION(actor->creature.facing)] << 19;
        }

        entity_kind = sprite->frame_index;
        if (entity_kind == 4 || entity_kind == 8) {
            s32 particles_left;

            play_sound_if_enabled(0x706);
            for (particles_left = 0x14; particles_left >= 0; particles_left--) {
                s32 particle_random;

                particle_random = rand();
                spawn_randomized_directional_effect(NODE_HEADER(body),
                    actor->creature.facing, 0x8080FF,
                    (particle_random & 0xFF) | 0x80);
            }
        }

        timer = body->action_timer--;
        if ((s16)timer <= 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 4;
            body->action_phase++;
        }

        if (sprite->frameTable != uboat_attack_charge_frames) {
            return;
        }
        sprite->frame_ticks = 0;
        return;
    }

    case U_BOAT_ATTACK_STRIKE:
    {
        s16 timer;

        timer = --body->action_timer;
        if (timer == 3 || (sprite->flags & SPRITE_OFFSCREEN)) {
            u8 *animation_ids;

            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);

            animation_ids = uboat_default_frames;
            SELECT_VIEW_FRAMES(sprite, animation_ids, actor->creature.facing);
            body->height_offset.parts.high = HOVER_HEIGHT;
            if (body->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(body, motion, sprite);
            }
        }

        if (body->action_timer > 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 2;
        body->action_phase++;
        return;
    }

    case U_BOAT_ATTACK_HOLD:
    {
        u16 timer;

        timer = body->action_timer--;
        if ((s16)timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 6;
        body->action_phase++;
        return;
    }

    case U_BOAT_ATTACK_RETURN:
    {
        s32 distance;
        s32 axis_position;
        s16 timer;

        timer = body->action_timer;
        if (timer != 0) {
            distance = sprite->tile_x << TILE_SHIFT;
            axis_position = motion->x.w.i;
            axis_position -= TILE_SIZE / 2;
            distance -= axis_position;
            motion->velocity_x.v = (distance << 16) / timer;

            axis_position = motion->y.w.i;
            distance = tile_origin(sprite->tile_y);
            axis_position -= TILE_SIZE / 2;
            distance -= axis_position;
            motion->velocity_y.v =
                (distance << 16) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_actor_turn_and_action;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->x.w.i = tile_center(sprite->tile_x);
        motion->y.w.i = tile_center(sprite->tile_y);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
    }
}
