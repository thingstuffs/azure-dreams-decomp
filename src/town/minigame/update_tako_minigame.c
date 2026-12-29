#include "script_symbols.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/runtime.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/map.h"
#include "town/minigame.h"
#include "town/minigame/tako_child_body.h"
#include "town/minigame/tako.h"
#include "town/minigame/effect.h"
#include "town/player/object.h"
#include "town/data.h"
#include "shared/pad_state.h"
#include "script_symbols.h"
#include "shared/disc_layout.h"

/* Runs the Tako game: ten timed volleys with the targets' throws shuffled, then sends the targets away and records a
 * new best score. */
void update_tako_minigame(TakoMinigameState *minigame)
{
    GameWork *scene_data;
    s32 phase;
    s32 loop_index;
    s32 particle_x;
    u16 flags;
    TakoChildNode **object_slot_2;
    s32 object_state;

    scene_data = &g_game_work;
    if (scene_data->controller.pressed & PAD_CROSS) {
        minigame->press_ticks = 0;
    }
    minigame->press_ticks++;

    phase = minigame->state;
    switch (phase) {
    default:
        break;

    case TAKO_GAME_BEGIN:
        load_default_object_palette(5);
        initialize_global_player_object();
        minigame->state = TAKO_GAME_WAIT_TARGETS;
        /* Fall through to the camera phase. */
    case TAKO_GAME_WAIT_TARGETS:
        {
            TakoChildNode *first_object;
            u16 round_delay;

            scene_data->view.view_offset.parts.vx +=
                (-0x80 - scene_data->view.view_offset.parts.vx) >> 1;
            first_object = minigame->targets[0];
            if (first_object->body.state != TAKO_TARGET_READY) {
                break;
            }
            scene_data->view.view_offset.parts.vx = -0x80;
            minigame->press_ticks = 0;
            round_delay = tako_target_timing_table[minigame->timing_pattern][minigame->round].delay;
            minigame->state = TAKO_GAME_ROUNDS;
            minigame->timer = round_delay;
            break;
        }

    case TAKO_GAME_ROUNDS:
        town_player_record.facing = ANGLE_QUARTER_TURN;
        flags = minigame->flags;

        if (flags & TAKO_GAME_THROW) {
            minigame->flags = flags & ~TAKO_GAME_THROW;
            minigame->round++;
            if (minigame->round >= 10) {
                minigame->state = TAKO_GAME_END;
                minigame->timer = 30;
                return;
            }
            minigame->timer = tako_target_timing_table[minigame->timing_pattern][minigame->round].delay;
            return;
        }

        minigame->timer--;
        if (minigame->timer > 0) {
            break;
        }
        minigame->flags |= TAKO_GAME_THROW;
        do {
            TakoChildNode **object_slot;

            loop_index = 2;
            object_slot = &minigame->targets[2];
            while (loop_index >= 0) {
                (*object_slot)->body.throw_index = rand() % 3;
                object_slot--;
                loop_index--;
            }
        } while (minigame->targets[0]->body.throw_index == minigame->targets[1]->body.throw_index ||
                 minigame->targets[1]->body.throw_index == minigame->targets[2]->body.throw_index ||
                 minigame->targets[2]->body.throw_index == minigame->targets[0]->body.throw_index);
        break;

    case TAKO_GAME_END:
        if (minigame->flags & TAKO_GAME_SHOT_ALIVE) {
            break;
        }
        minigame->timer--;
        if (minigame->timer > 0) {
            break;
        }
        SD_Call(AUDIO_FADE_SEQUENCE_FAST);

        loop_index = TAKO_TARGET_WAIT;
        object_state = loop_index;
        object_slot_2 = &minigame->targets[2];
        while (loop_index >= 0) {
            TakoChildBody *target = &(*object_slot_2)->body;

            object_slot_2--;
            loop_index--;
            target->timer = 0;
            target->state = object_state;
        }
        stop_player_and_return_to_standing();
        initialize_global_player_object();
        minigame->timer = 25;
        minigame->state = TAKO_GAME_FADE;
        break;

    case TAKO_GAME_FADE:
        if (minigame->timer < 15) {
            scene_data->view.view_offset.parts.vx >>= 1;
        }
        minigame->timer--;
        if (minigame->timer >= 0) {

            reference_tile_object.color.c.b += (0x90 - reference_tile_object.color.c.b) >> 1;
            reference_tile_object.color.c.g = reference_tile_object.color.c.b;
            reference_tile_object.color.c.r = reference_tile_object.color.c.b;
            for (loop_index = 7; loop_index >= 0; loop_index--) {
                particle_x = view_reference_entity.x.v +
                    (((rand() & 0x3F) - 0x20) << 16);
                create_tinted_animated_particle(0xF0F0F0, particle_x,
                              view_reference_entity.y.v +
                              (((rand() & 0x3F) - 0x20) << 16),
                              0);
            }
        }
        if (minigame->flags & TAKO_GAME_TARGET_ALIVE) {
            break;
        }
        if (minigame->timer > 0) {
            break;
        }
        scene_data->view.view_offset.parts.vx = 0;
        minigame->state = TAKO_GAME_RESULT;
        minigame->flags |= TAKO_GAME_OVER;
        break;

    case TAKO_GAME_RESULT:
        {
            s16 best_score;

            tw_sd_sq_ld_call(0x20, AUDIO_PLAY_SEQUENCE);
            stop_player_and_return_to_standing();
            best_score = GAME_STATE->tako_best_score;
            GAME_STATE->tako_best_score = best_score;
            if (best_score < minigame->score) {
                sound_set_cd_cue_parameters(0, DISC_TOWN_SOUND, TOWN_SOUND_RECORD_FROM, TOWN_SOUND_RECORD_TO);
                SD_Call(AUDIO_PLAY_CD_CUE);
                GAME_STATE->tako_best_score = minigame->score;
                set_resident_bit(F_sbs42_pad12); /* a new best score */
            } else {
                sound_set_cd_cue_parameters(0, DISC_TOWN_SOUND, TOWN_SOUND_NO_RECORD_FROM, TOWN_SOUND_NO_RECORD_TO);
                SD_Call(AUDIO_PLAY_CD_CUE);
                clear_resident_bit(F_sbs42_pad12);
            }
            clear_alternate_texture_regions(2);
            reference_tile_object.color.word = COLOR_NEUTRAL;
            NODE_MARK_REMOVE(minigame);
            break;
        }

    }
    minigame->flags &= ~(TAKO_GAME_TARGET_ALIVE | TAKO_GAME_SHOT_ALIVE);
}
