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
#include "town/minigame.h"
#include "engine/text.h"

#define CREATE_MOLE_BACKDROP(node, line, left, span) { \
    (node) = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next); \
    if ((node) != 0) { \
        (line) = NODE_BODY((node)); \
        (node)->update_callback = raise_object_flag_when_timer_expires; \
        register_node((node), build_menu_line_tile_packets); \
        (line)->panel.x = (left); \
        (line)->panel.y = 0x74; \
        (line)->panel.width = (span); \
        (line)->panel.height = 0x10; \
        (line)->panel.color = MOLE_NOTICE_BACKGROUND; \
        (line)->timer = 0x96; \
        (line)->panel.flags |= MENU_LINE_SEMI_TRANS; \
    } \
}

/* Speed up mole spawns as more surface, show survival or finish labels and check the score for a new record. */
void update_mole_game_controller(MoleGameController *controller)
{
    ObjectNodeHeader *object;
    TextGlyphBody *label;
    MenuLineBody *backdrop;
    SpriteFrameState *mole_sprite;
    u8 *finish_text;
    s16 spawn_interval;
    s16 surfaced_count;
    s32 zero;

    finish_text = mole_game_finish_label;
    surfaced_count = controller->moles_surfaced;
    spawn_interval = 42 - surfaced_count / 6;
    if (spawn_interval < 16) {
        spawn_interval = 16;
    }

    if (view_reference_entity.y.v > WORLD_UNITS(0x320)) {
        view_reference_entity.y.v = WORLD_UNITS(0x320);
    }

    switch (controller->state) {
    case MOLE_GAME_ROUND:
    case MOLE_GAME_SURVIVAL:
        if ((controller->timer % spawn_interval) == 0) {
            if (controller->spawns_left > 0 ||
                (controller->state == MOLE_GAME_SURVIVAL && (controller->flags & MOLE_GAME_NONE_MISSED))) {
                controller->timer = 0;
                controller->hole_index = (controller->hole_index + 1) & MOLE_PATH_INDEX_MASK;
                if (controller->state == MOLE_GAME_ROUND) {
                    controller->spawns_left--;
                }

                object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
                if (object != 0) {
                    u16 hole;
                    MoleActorBody *actor = NODE_BODY(object);
                    object->update_callback = update_actor_movement_animation_collision;
                    register_node(object, project_sprite_chain);
                    mole_sprite = object->sprite;
                    object->position->x.v = WORLD_UNITS(0x320);
                    object->position->y.v = WORLD_UNITS(0x2E0);
                    object->position->z.v = WORLD_UNITS(-4);
                    hole = controller->hole_index;
                    actor->controller = controller;
                    actor->hole = hole;
                    mole_sprite->scale_x = mole_sprite->scale_y = ONE;
                    mole_sprite->depth_bias = -0x100;
                    select_record_entry_and_value(mole_sprite, spawn_controller_actor_frames, 0);
                    mole_sprite->color.word = COLOR_NEUTRAL;
                }
                controller->flags |= MOLE_GAME_MOLE_ALIVE;
            }
        }
        controller->timer++;
        if (controller->flags & MOLE_GAME_MOLE_ALIVE) {
            break;
        }
        if (controller->spawns_left > 0) {
            break;
        }
        if (controller->flags & MOLE_GAME_NONE_MISSED) {
            controller->state = MOLE_GAME_BEGIN_SURVIVAL;
            break;
        }

        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = count_down_then_remove_glyph;
            register_node(object, build_text_glyph_sprites);
            label->x = 0x7C;
            label->y = 0x78;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->color = COLOR_NEUTRAL;
            label->text = finish_text;
            label->timer = 0x96;
        }

        CREATE_MOLE_BACKDROP(object, backdrop, 0x74, 0x58);
        controller->timer = 0x96;
        controller->state = MOLE_GAME_END;
        break;

    case MOLE_GAME_BEGIN_SURVIVAL:
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = count_down_then_remove_glyph;
            register_node(object, build_text_glyph_sprites);
            label->x = 0x80;
            label->y = 0x78;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->text = spawn_survival_label;
            label->color = COLOR_NEUTRAL;
            label->timer = 0x96;
        }

        CREATE_MOLE_BACKDROP(object, backdrop, 0x78, 0x50);
        controller->state = MOLE_GAME_WAIT_SURVIVAL;
        controller->timer = 0x64;
        break;

    case MOLE_GAME_WAIT_SURVIVAL:
        controller->timer--;
        if (controller->timer >= 0) {
            break;
        }
        controller->timer = 0;
        controller->state = MOLE_GAME_SURVIVAL;
        break;

    case MOLE_GAME_END:
        controller->timer--;
        if (controller->timer == 0x50) {
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
        }
        if (controller->timer >= 0) {
            break;
        }

        tw_sd_sq_ld_call(TOWN_SEQUENCE_AFTER_GAME, AUDIO_PLAY_SEQUENCE);
        clear_resident_bit(F_t_attack_enable);
        zero = 0;
        if (GAME_STATE->high_display_best_score < controller->score) {
            s32 disc_sector;
            disc_sector = DISC_TOWN_SOUND;
            sound_set_cd_cue_parameters(zero, disc_sector, TOWN_SOUND_RECORD_FROM, TOWN_SOUND_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            GAME_STATE->high_display_best_score = controller->score;
            set_resident_bit(F_sbs09_pad06); /* a new best score */
        } else {
            s32 disc_sector;
            disc_sector = DISC_TOWN_SOUND;
            sound_set_cd_cue_parameters(zero, disc_sector, zero, TOWN_SOUND_NO_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            clear_resident_bit(F_sbs09_pad06);
        }
        clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
        clear_resident_bit(F_minigame_tyu);
        controller->state = MOLE_GAME_REMOVE;
        controller->flags |= MOLE_GAME_OVER;
        break;

    case MOLE_GAME_REMOVE:
        NODE_MARK_REMOVE(controller);
    /* fallthrough */
    default:
        break;
    }
    controller->flags &= ~MOLE_GAME_MOLE_ALIVE;
}
