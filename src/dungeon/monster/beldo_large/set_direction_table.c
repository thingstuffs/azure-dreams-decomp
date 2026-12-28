/* Encounter direction tables and timed effect sequences. */
#include "dungeon/monster/beldo_large.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "shared/actor_action_flags.h"

/*
 * Installs the supplied sprite table and selects its eight-way entry using the input facing
 * relative to the camera.
 */
static __inline__ void set_direction_table(SpriteFrameState *sprite, ActorRecord *actor, u8 *frame_table) {
    SELECT_VIEW_FRAMES(sprite, frame_table, actor->creature.facing);
}

/* Advance the timed dungeon object sequence and update its direction table. */
void update_beldo_ribbon_volley(ActorRecord *body, ObjectPosition *motion,
                   SpriteFrameState *sprite, ActorRecord *actor) {
    s32 mode_2;
    s16 timer_2;
    switch (body->action_phase) {
    case 1:
        mode_2 = body->tail.scratch.beldo_large.pose;
        switch (mode_2) {
        case BELDO_FORM_FIRST:
            set_direction_table(sprite, actor, beldo_initial_form_spell_direction_frames);
            break;
        case BELDO_FORM_UNUSED:
            set_direction_table(sprite, actor, beldo_variant_form_spell_direction_frames);
            break;
        case BELDO_FORM_SECOND:
            set_direction_table(sprite, actor, beldo_mid_form_spell_direction_frames);
            break;
        case BELDO_FORM_THIRD:
            set_direction_table(sprite, actor, beldo_initial_form_spell_direction_frames + 0x18);
            break;
        }
        create_layered_sprite_pulse(motion);
        body->action_timer = 6;
        body->action_phase++;
        play_sound_if_enabled(0x703);
        return;

    case 2:
    {
        u16 timer;

        timer = --body->action_timer;
        if ((s16)timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            goto case0;
        return;
    }

    case 3:
    {
        u16 timer;
        s16 current_timer;

        timer = ++body->action_timer;
        if ((s16)timer == 1) {
            create_targeted_ribbon_trail(body, motion, sprite, &view_reference_entity, 0);
            current_timer = body->action_timer;
            if (current_timer == 1) {
                create_targeted_ribbon_trail(body, motion, sprite, &view_reference_entity, 1);
                if (body->action_timer == 1)
                    create_targeted_ribbon_trail(body, motion, sprite, &view_reference_entity, 2);
            }
        }
        if (body->action_timer == 0xB) {
            body->action_timer = 0;
            body->action_phase++;
        }
        return;
    }

    case 4:
    {
        s32 mode;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        mode = body->tail.scratch.beldo_large.pose;
        switch (mode) {
        case BELDO_FORM_FIRST:
            if (sprite->frameTable != beldo_initial_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_UNUSED:
            if (sprite->frameTable != beldo_variant_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_SECOND:
            if (sprite->frameTable != beldo_mid_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_THIRD:
            if (sprite->frameTable != beldo_initial_form_direction_frames + 0x18) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames + 0x18, actor->creature.facing);
            }
            break;
        default:
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case 5:
        timer_2 = body->action_timer++;
        if (timer_2 < 0x3C)
            return;

case0:
    case 0:
        body->action_timer = 0;
        body->action_phase++;
        return;

    case 6:
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        body->action_callback.handler = update_multi_form_actor_control;
        g_dungeon_status.active_actor = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
}
