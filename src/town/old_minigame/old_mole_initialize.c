#include "script_symbols.h"
#include "common.h"
#include "town/scene/object/menu_label_data.h"
#include "town/scene/collection.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene/object/menu_visual_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "script_symbols.h"


/* Starts the older mole game: its controller, the panel tiles and the text labels. */
s32 old_mole_initialize(void)
{
    FallingSceneController *anchor = 0;
    FallingSceneLabelTexts header_texts = falling_scene_header_label_texts;
    FallingSceneLabelTexts counter_texts = falling_scene_counter_label_texts;
    ObjectNodeHeader *object;
    TextGlyphBody *label;
    MenuLineBody *panel;
    s32 i;

    set_resident_bit_80050BFC(F_sbs09_pad05);
    load_default_object_palette_8003F8A8(7);
    func_800351A8(0x3E, 0);

    object = allocate_list_node_800374FC(0x136, &old_minigame_node_list);
    i = 2;
    if (object != 0) {
        anchor = NODE_BODY(object);
        object->update_callback = old_mole_update_controller;
        anchor->spawns_left = 0x1E;
        anchor->path_index = rand_80071494() & 3;
        anchor->flags |= MOLE_GAME_NONE_MISSED;
    }

    do {
        object = allocate_list_node_800374FC(1, &old_minigame_node_list);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = old_mole_retire_label_on_completion;
            register_node_8003BC18(object, build_text_glyph_sprites_8005860C);
            label->y = 0xB4;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, 498);
            label->x = 0x20 + i * 0x58;
            label->color = COLOR_NEUTRAL;
            label->text = header_texts.text[i];
            label->owner = anchor;
        }
        i--;
    } while (i >= 0);

    i = 2;
    while (i >= 0) {
        object = allocate_list_node_800374FC(1, &old_minigame_node_list);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = old_mole_update_counter_text;
            register_node_8003BC18(object, build_text_glyph_sprites_8005860C);
            label->y = 0xC4;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, 498);
            label->x = 0x28 + i * 0x58;
            label->color = COLOR_NEUTRAL;
            label->text = counter_texts.text[i];

            switch (i) {
            case 0:
                label->number = &anchor->score;
                break;
            case 2:
                label->number = &anchor->spawns_left;
                break;
            case 1:
                label->number = &anchor->moles_surfaced;
                break;
            }
            label->owner = anchor;
        }
        i--;
    }

    i = 2;
    while (i >= 0) {
        object = allocate_list_node_800374FC(1, &old_minigame_node_list);
        if (object != 0) {
            panel = NODE_BODY(object);
            object->update_callback = old_mole_fade_tile_on_completion;
            register_node_8003BC18(object, build_menu_line_tile_packets_8005888C);
            panel->panel.y = 0xB0;
            panel->panel.width = 0x50;
            panel->panel.height = 0x20;
            panel->panel.x = 0x1C + i * 0x58;
            panel->panel.blend_mode = BLEND_RATE_SUBTRACT;
            panel->panel.color = 0x00404040;
            panel->owner = anchor;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        i--;
    }

    return 0;
}

/* The case order of the switch and the position of anchor among the declarations are needed to match the
 * original. */
