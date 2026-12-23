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
    sprite->frameTable = frame_table;
    select_sprite_entry(sprite, frame_table[VIEW_DIRECTION(actor->facing)], 0);
}

/* Advance the timed dungeon object sequence and update its direction table. */
void advance_beldo_large_pose_sequence(ActorRecord *body, ObjectPosition *motion,
                   SpriteFrameState *sprite, ActorRecord *actor) {
    s32 mode_2;
    s16 timer_2;
    switch (body->action_phase) {
    case 1:
        mode_2 = body->tail.scratch.beldo_large.pose;
        switch (mode_2) {
        case BELDO_FORM_FIRST:
            set_direction_table(sprite, actor, beldo_large_frame_set_6);
            break;
        case BELDO_FORM_UNUSED:
            set_direction_table(sprite, actor, beldo_large_frame_set_17);
            break;
        case BELDO_FORM_SECOND:
            set_direction_table(sprite, actor, beldo_large_frame_set_18);
            break;
        case BELDO_FORM_THIRD:
            set_direction_table(sprite, actor, beldo_large_frame_set_6 + 0x18);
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
            if (current_timer == (s16)timer) {
                create_targeted_ribbon_trail(body, motion, sprite, &view_reference_entity, current_timer);
                if (body->action_timer == current_timer)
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
            if (sprite->frameTable != beldo_large_frame_set_2) {
                sprite->frameTable = beldo_large_frame_set_2;
                select_sprite_entry(sprite, beldo_large_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        case BELDO_FORM_UNUSED:
            if (sprite->frameTable != beldo_large_frame_set_5) {
                sprite->frameTable = beldo_large_frame_set_5;
                select_sprite_entry(sprite, beldo_large_frame_set_5[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        case BELDO_FORM_SECOND:
            if (sprite->frameTable != beldo_large_frame_set_1) {
                sprite->frameTable = beldo_large_frame_set_1;
                select_sprite_entry(sprite, beldo_large_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
            }
            break;
        case BELDO_FORM_THIRD:
            if (sprite->frameTable != beldo_large_frame_set_2 + 0x18) {
                sprite->frameTable = beldo_large_frame_set_2 + 0x18;
                select_sprite_entry(sprite, (beldo_large_frame_set_2 + 0x18)[VIEW_DIRECTION(actor->facing)], 0);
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
        actor->target_tile_x = actor->target_tile_y = 0;
        body->action_callback.handler = beldo_large_action_resume_address;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
}
