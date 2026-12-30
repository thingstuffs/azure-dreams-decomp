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
#include "shared/audio_commands.h"

enum {
    BELDO_TRAILS_BEGIN = 0,
    BELDO_TRAILS_PULSE = 1,
    BELDO_TRAILS_WAIT_PULSE = 2,
    BELDO_TRAILS_LAUNCH = 3,
    BELDO_TRAILS_RECENTER = 4,
    BELDO_TRAILS_PAUSE = 5,
    BELDO_TRAILS_RELEASE = 6
};

/*
 * Installs the supplied sprite table and selects its eight-way entry using the input facing
 * relative to the camera.
 */
static __inline__ void set_direction_table(SpriteFrameState *sprite, ActorRecord *actor, u8 *frame_table) {
    SELECT_VIEW_FRAMES(sprite, frame_table, actor->creature.facing);
}

/* Run an attack of Beldo: strike the pose of its form, send three ribbon trails at the player, pause and give
 * control back. */
void update_beldo_ribbon_volley(ActorRecord *body, ObjectPosition *position,
                                SpriteFrameState *sprite, ActorRecord *actor) {
    s32 form;
    s16 timer_2;
    switch (body->action_phase) {
    case BELDO_TRAILS_PULSE:
        form = body->tail.scratch.beldo_large.pose;
        switch (form) {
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
            set_direction_table(sprite, actor, beldo_initial_form_spell_direction_frames + BELDO_THIRD_FRAME_OFFSET);
            break;
        }
        create_layered_sprite_pulse(position);
        body->action_timer = 6;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        return;

    case BELDO_TRAILS_WAIT_PULSE: {
        u16 timer;

        timer = --body->action_timer;
        if ((s16)timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            goto case0;
        return;
    }

    case BELDO_TRAILS_LAUNCH: {
        u16 timer;
        s16 current_timer;

        timer = ++body->action_timer;
        if ((s16)timer == 1) {
            create_targeted_ribbon_trail(body, position, sprite, &view_reference_entity, TARGET_RIBBON_RED);
            current_timer = body->action_timer;
            if (current_timer == 1) {
                create_targeted_ribbon_trail(body, position, sprite, &view_reference_entity, TARGET_RIBBON_GREEN);
                if (body->action_timer == 1)
                    create_targeted_ribbon_trail(body, position, sprite, &view_reference_entity, TARGET_RIBBON_BLUE);
            }
        }
        if (body->action_timer == 11) {
            body->action_timer = 0;
            body->action_phase++;
        }
        return;
    }

    case BELDO_TRAILS_RECENTER: {
        s32 pose;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))
            return;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        pose = body->tail.scratch.beldo_large.pose;
        switch (pose) {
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
            if (sprite->frameTable != beldo_initial_form_direction_frames + BELDO_THIRD_FRAME_OFFSET) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames + BELDO_THIRD_FRAME_OFFSET,
                                   actor->creature.facing);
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

    case BELDO_TRAILS_PAUSE:
        timer_2 = body->action_timer++;
        if (timer_2 < 60)
            return;

case0:
    case BELDO_TRAILS_BEGIN:
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_TRAILS_RELEASE:
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        body->action_callback.handler = update_beldo_large_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
}
