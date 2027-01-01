#include "dungeon/monster/beldo_large_data.h"
#include "slus.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "shared/actor_action_flags.h"

/* ActorRecord.action_phase of the ribbon attack. */
enum BeldoRibbonAttackPhase {
    BELDO_RIBBON_BEGIN = 0, /* create the light */
    BELDO_RIBBON_CHARGE = 1, /* hold it for five ticks or until the frames end; off screen go on at once */
    BELDO_RIBBON_STRIKE = 2, /* let the ribbon go, make the player react to it and shake the view */
    BELDO_RIBBON_WAIT_FRAMES = 3, /* recenter when the animation loops or ends, or when Beldo is off screen */
    BELDO_RIBBON_PAUSE = 4, /* stand for 81 ticks */
    BELDO_RIBBON_FINISH = 5, /* give control back */
};

/* Runs Beldo's ribbon strike: charges, sends the ribbon at the player and sets off their damage reaction, then pauses
 * and returns to turn control. */
void update_beldo_ribbon_strike(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 form;
    ActorRecord *primary_actor;
    s16 old_timer;
    switch (body->action_phase) {
    case BELDO_RIBBON_BEGIN:
        create_layered_sprite_pulse(position);
        body->action_timer = 5;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        encounter_blink_update_flag = 0;
        return;

    case BELDO_RIBBON_CHARGE:
        body->action_timer--;
        if (body->action_timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_RIBBON_STRIKE:
        body->action_timer++;
        if (body->action_timer == 1) {
            create_eight_part_textured_ribbon(body, position, sprite, &view_reference_entity);
        }
        if (body->action_timer == 2) {
            primary_actor = primary_actor_record;
            ((PlayerRecord *)primary_actor)->damage_reaction_flags |= PLAYER_DAMAGE_REACTION_DUE;
            primary_actor->creature.movement_facing = primary_actor->creature.facing + ANGLE_HALF_TURN;
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_IMPACT_1);
            create_player_centered_sequence_effect(body, position, sprite);
        }
        if (body->action_timer == 11) {
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        return;

    case BELDO_RIBBON_WAIT_FRAMES:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        form = body->tail.scratch.beldo_large.pose;
        switch (form) {
        case BELDO_FORM_FIRST:
            if (sprite->frameTable != beldo_initial_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_UNUSED:
            if (sprite->frameTable != beldo_initial_form_direction_frames + BELDO_UNUSED_FRAME_OFFSET) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames + BELDO_UNUSED_FRAME_OFFSET,
                                   actor->creature.facing);
            }
            break;
        case BELDO_FORM_SECOND:
            if (sprite->frameTable != beldo_initial_form_direction_frames + BELDO_SECOND_FRAME_OFFSET) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames + BELDO_SECOND_FRAME_OFFSET,
                                   actor->creature.facing);
            }
            break;
        case BELDO_FORM_THIRD:
            if (sprite->frameTable != beldo_initial_form_direction_frames + BELDO_THIRD_FRAME_OFFSET) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames + BELDO_THIRD_FRAME_OFFSET,
                                   actor->creature.facing);
            }
            break;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_RIBBON_PAUSE:
        old_timer = body->action_timer++;
        if (old_timer < 80) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_RIBBON_FINISH:
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        body->action_callback.handler = update_beldo_large_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    default:
        return;
    }
}
