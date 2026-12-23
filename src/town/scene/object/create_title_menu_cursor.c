#include "common.h"
#include "town/scene/object/menu_label_data.h"
#include "town/scene/collection.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene/object/menu_visual_data.h"
#define AZ_FOREIGN_LOCAL_SET_RESIDENT_BIT_80050BFC
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_SET_RESIDENT_BIT_80050BFC

extern void set_resident_bit_80050BFC(s32, void *); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */

/* Build the title-screen menu: the cursor object plus the two rows of three entries, linked to the shared anchor. */
s32 create_title_menu_cursor(void)
{
    FallingSceneController *anchor = 0;
    FallingSceneLabelTexts header_texts = falling_scene_header_label_texts;
    FallingSceneLabelTexts counter_texts = falling_scene_counter_label_texts;
    ObjectNodeHeader *object;
    FallingSceneLabel *label;
    FallingScenePanel *panel;
    s32 shared_part_y;
    s32 i;
    s32 y_second;

    set_resident_bit_80050BFC(0x552, &falling_scene_counter_label_texts);
    load_default_object_palette_8003F8A8(7);
    func_800351A8(0x3E, 0);

    object = allocate_list_node_800374FC(0x136, &scene_object_factory_data);
    i = 2;
    if (object != 0) {
        anchor = NODE_BODY(object);
        object->update_callback = run_menu_entry_animation;
        anchor->count = 0x1E;
        anchor->phase = rand_80071494() & 3;
        anchor->flags |= 4;
    }

    shared_part_y = 0xD0;
    do {
        object = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = raise_object_flag_when_linked_flag_2;
            register_node_8003BC18(object, menu_entry_draw_callback_address);
            label->y = 0xB4;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->x = shared_part_y;
            label->color = 0x00808080;
            label->text = header_texts.text[i];
            label->owner = anchor;
        }
        i--;
        shared_part_y -= 0x58;
    } while (i >= 0);

    i = 2;
    y_second = 0xD8;
    while (i >= 0) {
        object = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = process_entry_and_raise_object_flag;
            register_node_8003BC18(object, menu_entry_draw_callback_address);
            label->y = 0xC4;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->x = y_second;
            label->color = 0x00808080;
            label->text = counter_texts.text[i];

            switch (i) {
            case 0:
                label->value_source = &anchor->value;
                break;
            case 2:
                label->value_source = &anchor->count;
                break;
            case 1:
                label->value_source = &anchor->level;
                break;
            }
            label->owner = anchor;
        }
        i--;
        y_second -= 0x58;
    }

    i = 2;
    shared_part_y = 0xCC;
    while (i >= 0) {
        object = allocate_list_node_800374FC(1, &scene_object_factory_data);
        i--;
        if (object != 0) {
            panel = NODE_BODY(object);
            object->update_callback = fade_scene_color_after_linked_flag;
            register_node_8003BC18(object, menu_cursor_object_template);
            panel->y = 0xB0;
            panel->width = 0x50;
            panel->height = 0x20;
            panel->x = shared_part_y;
            panel->mode = 2;
            panel->color = 0x00404040;
            panel->owner = anchor;
            panel->flags |= 1;
        }
        shared_part_y -= 0x58;
    }

    return 0;
}

/* The case order of the switch and the position of anchor among the declarations are needed to match the
 * original. */
