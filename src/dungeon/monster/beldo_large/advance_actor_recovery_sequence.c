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

typedef struct S_func_8016C64C_2 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[6];
    u8 *unk_2C;
} S_func_8016C64C_2;


extern void beldo_large_action_resume_address(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
#include "dungeon/monster/beldo_large_data.h"

/* Move the actor back to its tile, update its animation, and advance its recovery state. */
void advance_actor_recovery_sequence(ActorRecord *body, ObjectPosition *motion, S_func_8016C64C_2 *sprite,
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
    case 0:
        actor->hp_delta = 0;
        body->action_phase++;
        encounter_recovery_flag = 0;
        body->action_timer = 6;
        if (body->unk_B0.parts.state < 2) {
            return;
        }
        actor->facing = get_rounded_facing_and_rounding_flag(
            sprite->unk_24, sprite->unk_25,
            reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, &target_distance);
        body->sprite_direction = 1;
        return;

    case 1:
        frame_count = --body->action_timer;
        if (frame_count > 0) {
            motion->velocity_x.v =
                dir_step_x[(actor->movement_facing >> 9) & 7] << 18;
            motion->velocity_y.v =
                dir_step_y[(actor->movement_facing >> 9) & 7] << 18;
            return;
        }
        if (frame_count != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[(actor->movement_facing >> 9) & 7] << 18;
        motion->velocity_y.v =
            dir_step_y[(actor->movement_facing >> 9) & 7] << 18;
        body->action_timer = 8;
        body->action_phase++;
        return;

    case 2:
        frame_count = (body->action_timer);
        if (frame_count != 0) {
            tile_pos = sprite->unk_24 << 6;
            offset_pos = motion->x.w.i;
            offset_pos -= 0x20;
            motion->velocity_x.v =
                ((tile_pos - offset_pos) << 16) / frame_count;
            tile_pos = sprite->unk_25 << 6;
            offset_pos = motion->y.w.i;
            offset_pos -= 0x20;
            motion->velocity_y.v =
                ((tile_pos - offset_pos) << 16) / body->action_timer;
        }
        if ((body->action_timer--) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_phase++;

        switch (body->unk_AC.parts.mode) {
        case 0:
            anim_table = beldo_large_frame_set_2;
            if (sprite->unk_2C == anim_table) {
                return;
            }
            sprite->unk_2C = anim_table;
            select_sprite_entry(
                sprite,
                anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            return;
        case 1:
            current_anim = sprite->unk_2C;
            anim_table = beldo_large_frame_set_5;
            if (current_anim == anim_table) {
                return;
            }
            sprite->unk_2C = anim_table;
            select_sprite_entry(
                sprite,
                anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            return;
        case 2:
            current_anim = sprite->unk_2C;
            anim_table = beldo_large_frame_set_1;
            if (current_anim == anim_table) {
                return;
            }
            sprite->unk_2C = anim_table;
            select_sprite_entry(
                sprite,
                anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            return;
        case 3:
            anim_table = beldo_large_frame_set_3;
            if (sprite->unk_2C == anim_table) {
                return;
            }
            sprite->unk_2C = anim_table;
            select_sprite_entry(
                sprite,
                anim_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            return;
        default:
            return;
        }

    case 3:
        if (encounter_recovery_flag != 0) {
            if (D_80175DC0 == 0) {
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

    case 4:
        frame_count = ++body->action_timer;
        if (frame_count < 0x50) {
            return;
        }
        body->action_phase++;
        return;

    case 5:
        if (actor->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            switch (body->unk_AC.parts.mode) {
            case 0:
                begin_actor_display_action(body, motion, sprite, beldo_initial_form_defeat_direction_frames);
                return;
            case 1:
                begin_actor_display_action(body, motion, sprite, beldo_variant_form_defeat_direction_frames);
                return;
            case 2:
                begin_actor_display_action(body, motion, sprite, beldo_mid_form_defeat_direction_frames);
                return;
            case 3:
                begin_actor_display_action(body, motion, sprite, beldo_final_form_defeat_direction_frames);
                return;
            default:
                return;
            }
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->unk_24, sprite->unk_25);
        world_state = &g_dungeon_status;
        if (((u8 *)world_state->pending_display_owner) == (u8 *)actor - 0x20) {
            (*(u32 *)&world_state->pending_display_owner) &= 0x7FFFFFFF;
        }
        body->unk_8C.byte_ptr = beldo_large_action_resume_address;
        return;
    }
}
