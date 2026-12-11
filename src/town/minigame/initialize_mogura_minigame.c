#include "common.h"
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

#ifndef NULL
#define NULL 0
#endif

extern s32 text_sprite_builder_address[4];

/* Initializes shared state and three columns of linked display objects. */
s32 initialize_mole_minigame(void *unused_arg0, void *unused_arg1, void *unused_arg2, void *unused_arg3)
{
    MoleColumnTexts primary_values;
    MoleColumnTexts secondary_values;
    MoleGameController *parent_state;
    ObjectNodeHeader *object;
    TownTextSpriteInit *element;
    void *update_callback;
    void *render_data;
    void *value_ptr;
    s32 column;
    s32 x_first;
    s32 x_second;
    s32 x_third;
    s32 random_value;
    u16 element_flags;

    parent_state = NULL;
    primary_values = mogura_counter_label_texts;
    secondary_values = D_800200A8;

    tw_sd_sq_ld_call(0x24, 0x200);
    set_resident_bit(0x552);
    set_resident_bit(0xA4);
    set_resident_bit(0xA5);
    load_default_object_palette(7);
    set_packed_2bit_flag(0x3F, parent_state);

    object = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = &D_800243D8;
        parent_state->countdown = 0x1E;
        random_value = rand();
        parent_state->phase = random_value & 3;
        parent_state->flags |= 4;
    }

    column = 2;
    update_callback = &D_80024954;
    x_first = 0xD0;
    do {
        object = allocate_list_node(1, &scene_object_list_anchor.next);
        element = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, text_sprite_builder_address);
            element->y = 0xB4;
            element->blend_mode = 3;
            element->clut = 0x7C80;
            element->x = x_first;
            element->color = 0x808080;
            element->text = primary_values.texts[column];
            element->owner = parent_state;
        }
        column--;
        x_first -= 0x58;
    } while (column >= 0);

    column = 2;
    update_callback = &D_800249A0;
    x_second = 0xD8;
    do {
        object = allocate_list_node(1, &scene_object_list_anchor.next);
        element = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_callback;
            register_node(object, text_sprite_builder_address);
            element->y = 0xC4;
            element->blend_mode = 3;
            element->clut = 0x7C80;
            element->x = x_second;
            element->color = 0x808080;
            element->text = secondary_values.texts[column];
            switch (column) {
            case 0:
                element->value_source = &parent_state->score;
                break;
            case 1:
                element->value_source = &parent_state->rate;
                break;
            case 2:
                element->value_source = &parent_state->countdown;
                break;
            }
            element->owner = parent_state;
        }
        column--;
        x_second -= 0x58;
    } while (column >= 0);

    column = 2;
    update_callback = &D_80024A30;
    x_third = 0xCC;
    do {
        object = allocate_list_node(1, &scene_object_list_anchor.next);
        if (object != NULL) {
            SceneTileObject *third_element;
            render_data = build_menu_line_tile_packets;
            third_element = NODE_BODY(object);
            object->update_callback = update_callback;
            register_node(object, render_data);
            element_flags = third_element->panel.flags;
            third_element->panel.y = 0xB0;
            third_element->panel.width = 0x50;
            third_element->panel.height = 0x20;
            third_element->panel.x = x_third;
            third_element->panel.blend_mode = 2;
            third_element->panel.color = 0x404040;
            third_element->linked = parent_state;
            element_flags |= 1;
            third_element->panel.flags = element_flags;
        }
        column--;
        x_third -= 0x58;
    } while (column >= 0);

    return 0;
}
