#include "script_symbols.h"
#include "common.h"
#include "town/scene/object/menu_label_data.h"
#include "town/scene/collection.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene/object/menu_visual_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "script_symbols.h"
#include "engine/text.h"
#include "engine/util.h"

/* Starts the older mole game: its controller, the panel tiles and the text labels. */
s32 old_mole_initialize(void) {
    MoleGameController *anchor = NULL;
    MoleColumnTexts header_texts = old_mole_header_label_texts;
    MoleColumnTexts counter_texts = old_mole_counter_label_texts;
    ObjectNodeHeader *object;
    TextGlyphBody *label;
    MenuLineBody *panel;
    s32 i;

    old_minigame_set_resident_bit(F_sbs09_pad05);
    old_minigame_load_default_object_palette(7);
    old_minigame_set_packed_2bit_flag(0x3E, CATALOG_MARK_AVAILABLE);

    object = old_minigame_allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &old_minigame_node_list);
    i = MOLE_COLUMN_REMAINING;
    if (object != NULL) {
        anchor = NODE_BODY(object);
        object->update_callback = old_mole_update_controller;
        anchor->spawns_left = MOLE_ROUND_SIZE;
        anchor->hole_index = old_minigame_rand() & MOLE_PATH_INDEX_MASK;
        anchor->flags |= MOLE_GAME_NONE_MISSED;
    }

    do {
        object = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (object != NULL) {
            label = NODE_BODY(object);
            object->update_callback = old_mole_retire_label_on_completion;
            old_minigame_register_node(object, old_minigame_build_text_glyph_sprites);
            label->y = 180;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->x = 32 + i * 88;
            label->color = COLOR_NEUTRAL;
            label->text = header_texts.texts[i];
            label->owner = anchor;
        }
        i--;
    } while (i >= MOLE_COLUMN_HITS);

    i = MOLE_COLUMN_REMAINING;
    while (i >= MOLE_COLUMN_HITS) {
        object = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (object != NULL) {
            label = NODE_BODY(object);
            object->update_callback = old_mole_update_counter_text;
            old_minigame_register_node(object, old_minigame_build_text_glyph_sprites);
            label->y = 196;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->x = 40 + i * 88;
            label->color = COLOR_NEUTRAL;
            label->text = counter_texts.texts[i];

            switch (i) {
            case MOLE_COLUMN_HITS:
                label->number = &anchor->score;
                break;
            case MOLE_COLUMN_REMAINING:
                label->number = &anchor->spawns_left;
                break;
            case MOLE_COLUMN_EMERGED:
                label->number = &anchor->moles_surfaced;
                break;
            }
            label->owner = anchor;
        }
        i--;
    }

    i = MOLE_COLUMN_REMAINING;
    while (i >= MOLE_COLUMN_HITS) {
        object = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (object != NULL) {
            panel = NODE_BODY(object);
            object->update_callback = old_mole_fade_tile_on_completion;
            old_minigame_register_node(object, old_minigame_build_menu_line_tile_packets);
            panel->panel.y = 176;
            panel->panel.width = 80;
            panel->panel.height = 32;
            panel->panel.x = 28 + i * 88;
            panel->panel.blend_mode = BLEND_RATE_SUBTRACT;
            panel->panel.color = MINIGAME_PANEL_GRAY;
            panel->owner = anchor;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        i--;
    }

    return 0;
}

/* The order of the cases and the position of anchor among the declarations decide the order of the code. */
