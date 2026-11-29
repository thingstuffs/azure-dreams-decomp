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
#include "town/minigame/effect.h"
#include "town/player/object.h"
#include "town/data.h"

extern s16 D_800834C8[1];

/* Advances a three-object shuffle sequence and handles its effects and completion. */
void update_tako_minigame(TakoMinigameState *state)
{
    GameWork *scene_data;
    s32 phase;
    s32 loop_index;
    s32 particle_x;

    scene_data = &g_game_work;
    if (((u32)scene_data->pressed_buttons) & 0x40) {
        state->counter = 0;
    }
    state->counter++;

    phase = state->state;
    switch (phase) {
    default:
        break;

    case 0:
        load_default_object_palette(5);
        initialize_global_player_object();
        state->state = 1;
        /* Fall through to the camera phase. */
    case 1:
        {
            TakoMinigameState *init_state = state;
            TakoChildNode *first_object;
            u16 round_delay;

            scene_data->view.view_offset.parts.view_offset_x +=
                (-0x80 - scene_data->view.view_offset.parts.view_offset_x) >> 1;
            first_object = init_state->objects[0];
            if (first_object->body.state != 1) {
                break;
            }
            scene_data->view.view_offset.parts.view_offset_x = -0x80;
            init_state->counter = 0;
            round_delay = *(u16 *)(tako_target_timing_table +
                            init_state->table_x * 40 + init_state->table_y * 400);
            init_state->state = 2;
            init_state->timer = round_delay;
            break;
        }

    case 2:
        D_800834C8[0] = 0x400;
        {
            u16 flags = state->flags;

            if (flags & 1) {
                state->flags = flags & ~1;
                state->table_x++;
                if (state->table_x >= 10) {
                    state->state = 3;
                    state->timer = 30;
                    return;
                }
                state->timer = *(u16 *)(tako_target_timing_table +
                                        state->table_x * 40 + state->table_y * 400);
                return;
            }
        }

        state->timer--;
        if (state->timer > 0) {
            break;
    }
    state->flags |= 1;
    do {
        TakoChildNode **object_slot;

        loop_index = 2;
        object_slot = &state->objects[2];
        do {
            (*object_slot)->body.column_index = rand() % 3;
            object_slot--;
            loop_index--;
        } while (loop_index >= 0);
    } while (state->objects[0]->body.column_index == state->objects[1]->body.column_index ||
             state->objects[1]->body.column_index == state->objects[2]->body.column_index ||
             state->objects[2]->body.column_index == state->objects[0]->body.column_index);
    break;

case 3:
    if (state->flags & 4) {
        break;
    }
    state->timer--;
    if (state->timer > 0) {
        break;
    }
    SD_Call(0xB1);
    {
        TakoChildNode **object_slot;
        s32 object_state;

        loop_index = 2;
        object_state = loop_index;
        object_slot = &state->objects[2];
        do {
            TakoChildBody *target = &(*object_slot)->body;

            object_slot--;
            loop_index--;
            target->timer = 0;
            target->state = object_state;
        } while (loop_index >= 0);
    }
    initialize_player_object_data();
    initialize_global_player_object();
    state->timer = 25;
    state->state = 4;
    break;

case 4:
    if (state->timer < 15) {
        scene_data->view.view_offset.parts.view_offset_x >>= 1;
    }
    state->timer--;
    if (state->timer >= 0) {

        loop_index = 7;
        reference_tile_object.primitive_color.parts.color_b += (0x90 - reference_tile_object.primitive_color.parts.color_b) >> 1;
        reference_tile_object.primitive_color.parts.color_g = reference_tile_object.primitive_color.parts.color_b;
        reference_tile_object.primitive_color.parts.color_r = reference_tile_object.primitive_color.parts.color_b;
        do {
            particle_x = view_reference_entity.x.v +
                (((rand() & 0x3F) - 0x20) << 16);
            create_tinted_animated_particle(0xF0F0F0, particle_x,
                          view_reference_entity.y.v +
                          (((rand() & 0x3F) - 0x20) << 16),
                          0);
            loop_index--;
        } while (loop_index >= 0);
    }
    if (state->flags & 2) {
        break;
    }
    if (state->timer > 0) {
        break;
    }
    scene_data->view.view_offset.parts.view_offset_x = 0;
    state->state = 5;
    state->flags |= 8;
    break;

case 5:
    {
        u16 progress;
        s32 threshold;

        tw_sd_sq_ld_call(0x20, 0x200);
        initialize_player_object_data();
        progress = GAME_STATE->tako_best_score;
        GAME_STATE->tako_best_score = progress;
        threshold = state->threshold;
        if ((s16)progress < threshold) {
            sound_set_cd_cue_parameters(0, 0x2C3D, 0x01000001, 0x01000271);
            SD_Call(0x300);
            GAME_STATE->tako_best_score = state->threshold;
            set_resident_bit(0xAE4);
        } else {
            sound_set_cd_cue_parameters(0, 0x2C3D, 0, 0x01000290);
            SD_Call(0x300);
            clear_resident_bit(0xAE4);
        }
        clear_alternate_texture_regions(2);
        reference_tile_object.primitive_color.word = 0x00808080;
        ((ObjectNodeHeader *)state - 1)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }

    }
    state->flags &= ~6;
    return;
}
