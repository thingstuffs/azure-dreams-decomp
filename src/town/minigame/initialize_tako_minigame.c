#include "town/minigame/image_labels.h"
#include "town/minigame/tako.h"
#include "common.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/map.h"
#include "town/minigame.h"
#include "town/scene.h"
#include "town/minigame/position.h"
#include "town/minigame/state.h"
#include "town/minigame/tako_child_body.h"
#include "main/data.h"

/* Creates a parent object, three children, paired display rows, and a final display element. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_tako_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    TakoMinigameState *parent_state = NULL;
    void * left_data[2] = { tako_shot_count_label, tako_score_label };
    u8 *right_data[2] = { tako_shot_count_text_buffer, tako_score_text_buffer };
    ObjectNodeHeader *object;
    TakoChildBody *child_state;
    TakoLabelBody *left_state;
    TextEntryObject *right_state;
    SceneTileObject *final_state;
    SpriteFrameState *draw_state;
    ObjectPosition *packet;
    u8 *initial_data = tako_counter_text_template;
    u8 *src_byte;
    u8 *first_dst_byte;
    u8 *second_dst_byte;
    u8 initial_byte;
    s32 index;
    s32 final_color;
    s32 final_extent;

    tw_sd_sq_ld_call(0x24, 0x200);
    create_timed_sound(0x5A);
    set_packed_2bit_flag(0x3C, (s32)parent_state);

    object = allocate_flagged_object_node(2);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = D_80025BC8;
        parent_state->table_y = rand() & 1;
    }

    for (index = 2; index >= 0; index--) {
        object = allocate_flagged_object_node(0x136);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->objects[index] = (struct TakoChildNode *)object;
        if (object != NULL) {
            object->update_callback = D_8002582C;
            register_node(object, project_sprite_chain);
            child_state = NODE_BODY(object);
            draw_state = object->sprite;
            packet = object->position;
            packet->x.v = 0x05600000;
            packet->y.v = (index << 0x16) + 0x03E00000;
            packet->z.v = 0x00800000;
            packet->velocity_z.v = 0xFFFC0000;
            child_state->parent = parent_state;
            child_state->column_index = index;
            draw_state->scale_y = 0x1000;
            draw_state->scale_x = 0x1000;
            select_record_entry_and_value(draw_state, tako_minigame_sprites, 0);
            draw_state->color.word = 0x00808080;
            child_state->resource = tako_minigame_child_resource;
            init_scene_node_mode_1(&child_state->scene, object->position, tako_target_collision_bounds);
        }
    }

    for (index = 1; index >= 0; index--) {
        object = allocate_list_node(1, &scene_object_list_anchor.next);
        left_state = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = D_80026B78;
            register_node(object, text_sprite_builder_address);
            left_state->x = 0x20;
            left_state->blend_mode = 3;
            left_state->clut = 0x7C80;
            left_state->y = index * 0xC + 0x20;
            left_state->color = 0x00808080;
            left_state->text = left_data[index];
            left_state->parent = parent_state;
        }
    }

    index = 1;
    do {
        src_byte = initial_data + index;
        first_dst_byte = right_data[0] + index;
        second_dst_byte = right_data[1] + index;
        initial_byte = *src_byte;
        index--;
        do {
            *second_dst_byte = initial_byte;
            *first_dst_byte = initial_byte;
        } while (0);
    } while (index >= 0);

    for (index = 1; index >= 0; index--) {
        object = allocate_list_node(1, &scene_object_list_anchor.next);
        right_state = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = D_80026BC4;
            register_node(object, text_sprite_builder_address);
            right_state->x = 0x50;
            right_state->blend_mode = 3;
            right_state->clut = 0x7C80;
            right_state->y = index * 0xC + 0x20;
            right_state->color = 0x00808080;
            right_state->text = right_data[index];
            switch (index) {
            case 0:
                right_state->value = &parent_state->field_12;
                break;
            case 1:
                right_state->value = &parent_state->threshold;
                break;
            }
            right_state->configuration = parent_state;
        }
    }

    object = allocate_list_node(1, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = D_80026C54;
        register_node(object, build_menu_line_tile_packets);
        final_color = 0x00404040;
        final_state = NODE_BODY(object);
        final_extent = 0x1C;
        final_state->panel.x = final_extent;
        final_state->panel.y = final_extent;
        final_state->panel.width = 0x48;
        final_state->panel.height = final_extent;
        final_state->panel.blend_mode = 2;
        final_state->panel.flags |= 1;
        final_state->panel.color = final_color;
        final_state->linked = parent_state;
    }

    return 0;
}

