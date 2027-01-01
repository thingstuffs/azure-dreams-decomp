#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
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

/* Sprite frame indices for U-Boat’s forward charge. */
enum UBoatChargeFrame {
    U_BOAT_CHARGE_START_FRAME = 1, /* Start the charge clip here and accelerate forward */
    U_BOAT_CHARGE_FIRST_SPRAY_FRAME = 4, /* Play the wake sound and throw up the first spray */
    U_BOAT_CHARGE_SECOND_SPRAY_FRAME = 8, /* Play the wake sound and throw up the second spray */
};

/* Animates U-Boat's draw-back and forward charge with directional particles and resolves the hit. At the end of the
 * return phase it spends MP before snapping to the tile centre. */
void update_u_boat_charge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {

    switch (body->action_phase) {

    case U_BOAT_ATTACK_BEGIN:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = U_BOAT_ATTACK_RETURN;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);

            SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
            if (body->tail.scratch.u_boat.sprite_copy_count != 0) {
                return;
            }
            create_owner_linked_directional_object(body, position, sprite);
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 2;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;

    case U_BOAT_ATTACK_PAUSE:
        if (body->action_timer-- > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

        body->action_timer = 18;
        body->action_phase++;
        position->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 18;
        position->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 18;
        return;

    case U_BOAT_ATTACK_CHARGE:
        if (body->action_timer == 11) {
            position->velocity_x.v = 0;
            position->velocity_y.v = 0;
        }

        if (body->action_timer == 8) {
            sprite->frameTable = uboat_attack_charge_frames;
            select_sprite_entry(sprite,
                                uboat_attack_charge_frames[VIEW_DIRECTION(actor->creature.facing)],
                                U_BOAT_CHARGE_START_FRAME);

            position->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 19;
            position->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 19;
        }

        if (sprite->frame_index == U_BOAT_CHARGE_FIRST_SPRAY_FRAME ||
            sprite->frame_index == U_BOAT_CHARGE_SECOND_SPRAY_FRAME) {
            s32 particle_index;

            play_sound_if_enabled(AUDIO_U_BOAT_WAKE);
            for (particle_index = 0x14; particle_index >= 0; particle_index--) {
                s32 particle_random;

                particle_random = rand();
                spawn_randomized_directional_effect(NODE_HEADER(body),
                                                    actor->creature.facing, 0x8080FF,
                                                    (particle_random & 0xFF) | 0x80);
            }
        }

        if (body->action_timer-- <= 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 4;
            body->action_phase++;
        }

        if (sprite->frameTable != uboat_attack_charge_frames) {
            return;
        }
        sprite->frame_ticks = 0;
        return;

    case U_BOAT_ATTACK_STRIKE: {
        s16 timer;

        timer = --body->action_timer;
        if (timer == 3 || (sprite->flags & SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);

            SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
            body->height_offset.w.i = HOVER_HEIGHT;
            if (body->tail.scratch.u_boat.sprite_copy_count == 0) {
                create_owner_linked_directional_object(body, position, sprite);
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
        if (body->action_timer-- > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 6;
        body->action_phase++;
        return;

    case U_BOAT_ATTACK_RETURN: {
        s32 return_dx;
        s32 return_dy;
        s16 timer;

        timer = body->action_timer;
        if (timer != 0) {
            return_dx = distance_to_tile_center(sprite->tile_x, position->x.w.i);
            position->velocity_x.v = (return_dx << 16) / timer;

            return_dy = distance_to_tile_center(sprite->tile_y, position->y.w.i);
            position->velocity_y.v =
                (return_dy << 16) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_u_boat_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        position->velocity_x.v = 0;
        position->velocity_y.v = 0;
        position->x.w.i = tile_center(sprite->tile_x);
        position->y.w.i = tile_center(sprite->tile_y);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
    }
}
