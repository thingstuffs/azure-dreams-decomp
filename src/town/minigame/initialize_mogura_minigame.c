#include "script_symbols.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "shared/object_node.h"
#include "shared/town_state.h"
#include "engine/runtime.h"
#include "engine/node.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/map.h"
#include "town/minigame.h"
#include "main/data.h"
#include "town/data.h"
#include "script_symbols.h"
#include "engine/text.h"



/* Initializes shared state and three columns of linked display objects. */
s32 initialize_mole_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    MoleColumnTexts label_texts;
    MoleColumnTexts value_texts;
    MoleGameController *parent_state;
    ObjectNodeHeader *object;
    TextGlyphBody *label;
    void *update_callback;
    s32 (*draw_callback)(MenuLineBody *, struct ObjectPosition *, struct SpriteFrameState *);
    s32 column;
    s32 random_value;
    u16 element_flags;

    parent_state = NULL;
    label_texts = mogura_counter_label_texts;
    value_texts = mogura_counter_value_texts;

    tw_sd_sq_ld_call(TOWN_SEQUENCE_MINIGAME, AUDIO_PLAY_SEQUENCE);
    set_resident_bit(F_sbs09_pad05);
    set_resident_bit(F_t_attack_enable);
    set_resident_bit(F_minigame_tyu);
    load_default_object_palette(7);
    set_packed_2bit_flag(CATALOG_FLAG_MOLE, CATALOG_MARK_AVAILABLE);

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = &update_mole_game_controller;
        parent_state->spawns_left = MOLE_ROUND_SIZE;
        random_value = rand();
        parent_state->hole_index = random_value & MOLE_PATH_INDEX_MASK;
        parent_state->flags |= MOLE_GAME_NONE_MISSED;
    }

    column = MOLE_COLUMN_REMAINING;
    update_callback = &retire_scene_label_after_completion_flag;
    while (column >= MOLE_COLUMN_HITS) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        label = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, build_text_glyph_sprites);
            label->y = 0xB4;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->x = 0x20 + column * 0x58;
            label->color = COLOR_NEUTRAL;
            label->text = label_texts.texts[column];
            label->owner = parent_state;
        }
        column--;
    }

    column = MOLE_COLUMN_REMAINING;
    update_callback = &refresh_mogura_counter_text;
    while (column >= MOLE_COLUMN_HITS) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        label = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, build_text_glyph_sprites);
            label->y = 0xC4;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->x = 0x28 + column * 0x58;
            label->color = COLOR_NEUTRAL;
            label->text = value_texts.texts[column];
            switch (column) {
            case MOLE_COLUMN_HITS:
                label->number = &parent_state->score;
                break;
            case MOLE_COLUMN_EMERGED:
                label->number = &parent_state->moles_surfaced;
                break;
            case MOLE_COLUMN_REMAINING:
                label->number = &parent_state->spawns_left;
                break;
            }
            label->owner = parent_state;
        }
        column--;
    }

    column = MOLE_COLUMN_REMAINING;
    update_callback = &fade_scene_tile_after_completion_flag;
    while (column >= MOLE_COLUMN_HITS) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != NULL) {
            MenuLineBody *panel;
            draw_callback = build_menu_line_tile_packets;
            panel = NODE_BODY(object);
            object->update_callback = update_callback;
            register_node(object, draw_callback);
            element_flags = panel->panel.flags;
            panel->panel.y = 0xB0;
            panel->panel.width = 0x50;
            panel->panel.height = 0x20;
            panel->panel.x = 0x1C + column * 0x58;
            panel->panel.blend_mode = BLEND_RATE_SUBTRACT;
            panel->panel.color = MINIGAME_PANEL_GRAY;
            panel->owner = parent_state;
            element_flags |= MENU_LINE_SEMI_TRANS;
            panel->panel.flags = element_flags;
        }
        column--;
    }

    return 0;
}
