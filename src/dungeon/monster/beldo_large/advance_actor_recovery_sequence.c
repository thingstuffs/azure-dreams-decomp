#include "dungeon/data.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/level/movement_limits.h"

/* ActorRecord.action_phase of ACTOR_STATE_RECOIL. */
enum BeldoRecoilPhase {
    BELDO_RECOIL_HIT = 0, /* clear the damage, turn to the player */
    BELDO_RECOIL_KNOCK_BACK = 1, /* fly back for six ticks */
    BELDO_RECOIL_GLIDE_BACK = 2, /* glide back to the tile for nine ticks */
    BELDO_RECOIL_WAIT_SCENE = 3, /* wait for the scripted scene, if one was asked for */
    BELDO_RECOIL_WAIT_CUE = 4, /* wait 80 ticks after the CD cue */
    BELDO_RECOIL_FINISH = 5, /* start the defeat without HP, or give control back */
};

/* Move the actor back to its tile, update its animation, and advance its recovery state. */
void advance_actor_recovery_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *actor)
{
    s16 target_distance;
    s16 frame_count;
    s32 tile_pos;
    s32 offset_pos;
    u8 *anim_table;
    u8 *current_anim;
    DungeonGlobalStatus *world_state;

    switch (body->action_phase) {
    case BELDO_RECOIL_HIT:
        actor->hp_delta = 0;
        body->action_phase++;
        encounter_recovery_flag = 0;
        body->action_timer = 6;
        if (body->tail.scratch.beldo_large.state < 2) {
            return;
        }
        actor->facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &target_distance);
        body->sprite_direction = 1;
        return;

    case BELDO_RECOIL_KNOCK_BACK:
        frame_count = --body->action_timer;
        if (frame_count > 0) {
            motion->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 18;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 18;
            return;
        }
        if (frame_count != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 18;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 18;
        body->action_timer = 8;
        body->action_phase++;
        return;

    case BELDO_RECOIL_GLIDE_BACK:
        frame_count = body->action_timer;
        if (frame_count != 0) {
            tile_pos = sprite->tile_x << 6;
            offset_pos = motion->x.w.i;
            offset_pos -= TILE_SIZE / 2;
            motion->velocity_x.v =
                ((tile_pos - offset_pos) << 16) / frame_count;
            tile_pos = sprite->tile_y << 6;
            offset_pos = motion->y.w.i;
            offset_pos -= TILE_SIZE / 2;
            motion->velocity_y.v =
                ((tile_pos - offset_pos) << 16) / body->action_timer;
        }
        if ((body->action_timer--) > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;

        switch (body->tail.scratch.beldo_large.pose) {
        case BELDO_FORM_FIRST:
            anim_table = beldo_large_frame_set_2;
            if (sprite->frameTable == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->facing);
            return;
        case BELDO_FORM_UNUSED:
            current_anim = sprite->frameTable;
            anim_table = beldo_large_frame_set_5;
            if (current_anim == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->facing);
            return;
        case BELDO_FORM_SECOND:
            current_anim = sprite->frameTable;
            anim_table = beldo_large_frame_set_1;
            if (current_anim == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->facing);
            return;
        case BELDO_FORM_THIRD:
            anim_table = beldo_large_frame_set_3;
            if (sprite->frameTable == anim_table) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->facing);
            return;
        default:
            return;
        }

    case BELDO_RECOIL_WAIT_SCENE:
        if (encounter_recovery_flag != 0) {
            if (beldo_large_recovery_ready_flag == 0) {
                return;
            }
            if (actor->hp == 0) {
                body->action_timer = 0;
                body->action_phase += 2;
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        body->action_phase += 2;
        return;

    case BELDO_RECOIL_WAIT_CUE:
        frame_count = ++body->action_timer;
        if (frame_count < 0x50) {
            return;
        }
        body->action_phase++;
        return;

    case BELDO_RECOIL_FINISH:
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            switch (body->tail.scratch.beldo_large.pose) {
            case BELDO_FORM_FIRST:
                begin_actor_display_action(body, motion, sprite, beldo_initial_form_defeat_direction_frames);
                return;
            case BELDO_FORM_UNUSED:
                begin_actor_display_action(body, motion, sprite, beldo_variant_form_defeat_direction_frames);
                return;
            case BELDO_FORM_SECOND:
                begin_actor_display_action(body, motion, sprite, beldo_mid_form_defeat_direction_frames);
                return;
            case BELDO_FORM_THIRD:
                begin_actor_display_action(body, motion, sprite, beldo_final_form_defeat_direction_frames);
                return;
            default:
                return;
            }
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        world_state = &g_dungeon_status;
        if (world_state->pending_display_owner == NODE_HEADER(actor)) {
            (*(u32 *)&world_state->pending_display_owner) &= ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_multi_form_actor_control;
        return;
    }
}
