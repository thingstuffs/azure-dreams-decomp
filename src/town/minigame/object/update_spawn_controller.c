#include "script_symbols.h"
#include "common.h"
#include "shared/game_state.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "town/map.h"
#include "town/minigame/object.h"
#include "town/data.h"



#include "slus.h"
#include "main/data.h"
#include "town/scene/flags.h"
#include "shared/disc_layout.h"

/* Advances object spawning, result displays, and high-score handling. */
void update_mole_game_controller(MoleGameController *controller)
{
    ObjectNodeHeader *object;
    TextGlyphBody *label;
    MenuLineBody *backdrop;
    SpriteFrameState *inner_data;
    u8 *callback;
    s16 spawn_interval;
    s16 spawn_rate;
    s32 score_threshold;
    s16 best_score;
    s32 dialog_zero;

    callback = mole_game_finish_label;
    spawn_rate = controller->moles_surfaced;
    spawn_interval = 42 - spawn_rate / 6;
    if (spawn_interval < 16) {
        spawn_interval = 16;
    }

    if (view_reference_entity.y.v > WORLD_UNITS(0x320)) {
        view_reference_entity.y.v = WORLD_UNITS(0x320);
    }

    switch (controller->state) {
    case 0:
    case 1:
        if ((controller->timer % spawn_interval) == 0) {
            if (controller->spawns_left > 0 || (controller->state == 1 && (controller->flags & 4))) {
                controller->timer = 0;
                controller->hole_index = (controller->hole_index + 1) & 3;
                if (controller->state == 0) {
                    controller->spawns_left--;
                }

                object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
                if (object != 0) {
                    u16 object_phase;
                    MoleActorBody *object_tail = NODE_BODY(object);
                    object->update_callback = update_actor_movement_animation_collision;
                    register_node(object, project_sprite_chain);
                    inner_data = object->sprite;
                    object->position->x.v = WORLD_UNITS(0x320);
                    object->position->y.v = WORLD_UNITS(0x2E0);
                    object->position->z.v = WORLD_UNITS(-4);
                    object_phase = controller->hole_index;
                    object_tail->controller = controller;
                    object_tail->hole = object_phase;
                    inner_data->scale_x = inner_data->scale_y = ONE;
                    inner_data->depth_bias = -0x100;
                    select_record_entry_and_value(inner_data, spawn_controller_actor_frames, 0);
                    inner_data->color.word = COLOR_NEUTRAL;
                }
                controller->flags |= 1;
            }
        }
        controller->timer++;
        if (controller->flags & 1) {
            break;
        }
        if (controller->spawns_left > 0) {
            break;
        }
        if (controller->flags & 4) {
            controller->state = 2;
            break;
        }

        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = count_down_then_remove_glyph;
            register_node(object, build_text_glyph_sprites);
            label->x = 0x7C;
            label->y = 0x78;
            label->clut = CLUT_ID(0, 498);
            label->color = 0x00808080;
            label->text = callback;
            label->timer = 0x96;
        }

        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            backdrop = NODE_BODY(object);
            object->update_callback = raise_object_flag_when_timer_expires;
            register_node(object, build_menu_line_tile_packets);
            backdrop->panel.x = 0x74;
            backdrop->panel.y = 0x74;
            backdrop->panel.width = 0x58;
            backdrop->panel.height = 0x10;
            backdrop->panel.color = 0x00101010;
            backdrop->timer = 0x96;
            backdrop->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        controller->timer = 0x96;
        controller->state = 3;
        break;

    case 2:
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = count_down_then_remove_glyph;
            register_node(object, build_text_glyph_sprites);
            label->x = 0x80;
            label->y = 0x78;
            label->clut = CLUT_ID(0, 498);
            label->text = spawn_survival_label;
            label->color = 0x00808080;
            label->timer = 0x96;
        }

        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            backdrop = NODE_BODY(object);
            object->update_callback = raise_object_flag_when_timer_expires;
            register_node(object, build_menu_line_tile_packets);
            backdrop->panel.x = 0x78;
            backdrop->panel.y = 0x74;
            backdrop->panel.width = 0x50;
            backdrop->panel.height = 0x10;
            backdrop->panel.color = 0x00101010;
            backdrop->timer = 0x96;
            backdrop->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        controller->state = 4;
        controller->timer = 0x64;
        break;

    case 4:
        controller->timer--;
        if (controller->timer >= 0) {
            break;
        }
        controller->timer = 0;
        controller->state = 1;
        break;

    case 3:
        controller->timer--;
        if (controller->timer == 0x50) {
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
        }
        if (controller->timer >= 0) {
            break;
        }

        tw_sd_sq_ld_call(0x20, 0x200);
        clear_resident_bit(F_t_attack_enable);
        best_score = GAME_STATE->high_display_best_score;
        GAME_STATE->high_display_best_score = best_score;
        score_threshold = controller->score;
        dialog_zero = 0;
        if (best_score < score_threshold) {
            s32 dialog_id;
            dialog_id = DISC_TOWN_SOUND;
            sound_set_cd_cue_parameters(dialog_zero, dialog_id, TOWN_SOUND_RECORD_FROM, TOWN_SOUND_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            GAME_STATE->high_display_best_score = controller->score;
            set_resident_bit(F_sbs09_pad06); /* a new best score */
        } else {
            s32 dialog_id;
            dialog_id = DISC_TOWN_SOUND;
            sound_set_cd_cue_parameters(dialog_zero, dialog_id, dialog_zero, TOWN_SOUND_NO_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            clear_resident_bit(F_sbs09_pad06);
        }
        clear_alternate_texture_regions(1);
        clear_resident_bit(F_minigame_tyu);
        controller->state = 5;
        controller->flags |= 2;
        break;

    case 5:
        NODE_MARK_REMOVE(controller);
    /* fallthrough */
    default:
        break;
    }
    controller->flags &= 0xFFFE;
}
