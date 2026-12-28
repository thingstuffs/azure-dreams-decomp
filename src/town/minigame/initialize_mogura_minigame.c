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



/* Initializes shared state and three columns of linked display objects. */
s32 initialize_mole_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    MoleColumnTexts primary_values;
    MoleColumnTexts secondary_values;
    MoleGameController *parent_state;
    ObjectNodeHeader *object;
    TextGlyphBody *element;
    void *update_callback;
    void *render_data;
    s32 column;
    s32 random_value;
    u16 element_flags;

    parent_state = NULL;
    primary_values = mogura_counter_label_texts;
    secondary_values = mogura_counter_value_texts;

    tw_sd_sq_ld_call(0x24, 0x200);
    set_resident_bit(F_sbs09_pad05);
    set_resident_bit(F_t_attack_enable);
    set_resident_bit(F_minigame_tyu);
    load_default_object_palette(7);
    set_packed_2bit_flag(0x3F, 0);

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = &update_mole_game_controller;
        parent_state->spawns_left = 0x1E;
        random_value = rand();
        parent_state->hole_index = random_value & 3;
        parent_state->flags |= MOLE_GAME_NONE_MISSED;
    }

    column = 2;
    update_callback = &retire_scene_label_after_completion_flag;
    while (column >= 0) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        element = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, build_text_glyph_sprites);
            element->y = 0xB4;
            element->blend_mode = BLEND_RATE_ADD_QUARTER;
            element->clut = CLUT_ID(0, 498);
            element->x = 0x20 + column * 0x58;
            element->color = COLOR_NEUTRAL;
            element->text = primary_values.texts[column];
            element->owner = parent_state;
        }
        column--;
    }

    column = 2;
    update_callback = &refresh_mogura_counter_text;
    while (column >= 0) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        element = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, build_text_glyph_sprites);
            element->y = 0xC4;
            element->blend_mode = BLEND_RATE_ADD_QUARTER;
            element->clut = CLUT_ID(0, 498);
            element->x = 0x28 + column * 0x58;
            element->color = COLOR_NEUTRAL;
            element->text = secondary_values.texts[column];
            switch (column) {
            case 0:
                element->number = &parent_state->score;
                break;
            case 1:
                element->number = &parent_state->moles_surfaced;
                break;
            case 2:
                element->number = &parent_state->spawns_left;
                break;
            }
            element->owner = parent_state;
        }
        column--;
    }

    column = 2;
    update_callback = &fade_scene_tile_after_completion_flag;
    while (column >= 0) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        if (object != NULL) {
            MenuLineBody *third_element;
            render_data = build_menu_line_tile_packets;
            third_element = NODE_BODY(object);
            object->update_callback = update_callback;
            register_node(object, render_data);
            element_flags = third_element->panel.flags;
            third_element->panel.y = 0xB0;
            third_element->panel.width = 0x50;
            third_element->panel.height = 0x20;
            third_element->panel.x = 0x1C + column * 0x58;
            third_element->panel.blend_mode = BLEND_RATE_SUBTRACT;
            third_element->panel.color = 0x404040;
            third_element->owner = parent_state;
            element_flags |= MENU_LINE_SEMI_TRANS;
            third_element->panel.flags = element_flags;
        }
        column--;
    }

    return 0;
}
