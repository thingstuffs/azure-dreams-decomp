#include "shared/town_object.h"
#include "town/map/resource.h"
#include "modules/town_map_props.h"
#include "shared/dir_step.h"
#include "town/scene/list_setup.h"
#include "shared/game_work.h"
#include "town/person/position.h"
#include "sdk/libc.h"
#include "engine/item.h"
#include "town/map.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/map/object.h"
/* UNION: town_map_mod_yorozu_item stores the position words, overwrites the high halfword of the third word
 * and reads that word back whole before passing the buffer on. */
typedef union
{
    s32 w[5];
    s16 h[10];
}
SpBuf;

/* town_map_mod_yorozu_item: Creates a town object by type and initializes its position and display data. */
void town_map_mod_yorozu_item(s16 *tile_data, s16 object_type, s32 spawn_value)
{
    SpBuf position;
    s16 direction;
    s32 spawn_param;
    s32 x;
    s32 y_or_state;
    ObjectNodeHeader *object;
    TownObjectRecord *body;
    s32 *variant_row;
    s32 shifted_type_index;
    s32 part_index;
    s32 entry_index;
    u16 display_flags;
    u16 alt_display_flags;
    SpriteFrameState *display_data;
    u8 *name_buffer;
    entry_index = 0;
    spawn_param = spawn_value;
    shifted_type_index = (s16)(object_type - 1) << 16;
    x = tile_data[0] + 8;
    y_or_state = tile_data[1] + 8;
    position.w[2] = -0x800000;
    switch (shifted_type_index >> 16) {
    case 0:
    case 1:
        fill_wrapped_tile_pair(x, y_or_state, object_type, spawn_param);
        return;

    case 7:
        fill_wrapped_four_by_four_grid((s16)x, y_or_state, spawn_param);
        return;

    case 15:
        entry_index++;

    /* fallthrough */
    case 14:
        entry_index++;

    /* fallthrough */
    case 13:
        direction = tile_data[3];
        if (direction < 2) {
            x++;
        }
        if (direction == 1) {
            y_or_state++;
        }
        position.w[0] = ((x << 6) - (dir_step_y[direction * 2] << 3)) << 16;
        position.w[1] = ((y_or_state << 6) + (dir_step_x[direction * 2] << 3)) << 16;
        position.w[2] = 0;
        variant_row = yorozu_cycling_prop_mesh_pairs[entry_index];
        object = create_positioned_visual_object(position.w, cycle_prop_output_values, direction << 10, *variant_row);
        body = NODE_BODY(object);
        body->tail.mesh_prop.mesh_indices = variant_row;
        break;

    case 5:
        entry_index++;

    /* fallthrough */
    case 6:
        position.w[0] = x << 22;
        position.w[1] = y_or_state << 22;
        position.w[2] = -0x80000;
        for (part_index = 1; part_index >= 0; part_index--) {
            create_positioned_visual_object(position.w, no_op_effect_callback, 0, yorozu_paired_prop_meshes[entry_index][part_index]);
        }
        return;

    case 8:
    {
        position.w[0] = x << 22;
        position.w[1] = y_or_state << 22;
        position.w[2] = -0x80000;
        for (entry_index = 3; entry_index >= 0; entry_index--) {
            create_positioned_visual_object(position.w, no_op_effect_callback, 0, yorozu_multi_part_prop_meshes[entry_index]);
        }
        position.w[0] = (x << 22) + 0x01000000;
        position.w[1] = (y_or_state << 22) + 0x01600000;
        position.h[5] = 0;
        object = create_town_prop_graphic_object(position.w, no_op_effect_callback, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        object->sprite->depth_bias = 0x18;
        break;
    }

    case 3:
    case 9:
    case 16:
    case 29:
    case 30:
        position.w[0] = (x << 22) + 0x200000;
        position.w[1] = (y_or_state << 22) + 0x200000;
        position.h[5] = query_lowered_transform_position(position.w);
        if (position.w[2] > 0) {
            position.w[2] = 0;
        }
        object = create_town_prop_graphic_object(position.w, no_op_effect_callback, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        if (object_type == 0xA) {
            display_data = object->sprite;
            display_data->depth_bias = 0x20;
        }
        break;

    case 19:
        entry_index++;

    /* fallthrough */
    case 18:
        entry_index++;

    /* fallthrough */
    case 21:
        entry_index++;

    /* fallthrough */
    case 4:
        entry_index++;

    /* fallthrough */
    case 2:
        position.w[0] = (x << 22) + 0x200000;
        position.w[1] = (y_or_state << 22) + 0x200000;
        position.h[5] = query_lowered_transform_position(position.w);
        object = create_town_prop_graphic_object(position.w, cycle_prop_animation, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.sprite_prop.sources[0] = yorozu_toggle_prop_sprite_sources[entry_index][0];
        body->tail.sprite_prop.sources[1] = yorozu_toggle_prop_sprite_sources[entry_index][1];
        if (object_type == 0x13) {
            display_data = object->sprite;
            display_flags = display_data->flags;
            display_data->tpage_abr = 0;
            display_data->flags = display_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        }
        break;

    case 20:
        entry_index++;

    /* fallthrough */
    case 22:
        position.w[0] = (x << 22) + 0x200000;
        position.w[1] = (y_or_state << 22) + 0x200000;
        position.h[5] = query_lowered_transform_position(position.w);
        object = create_town_prop_graphic_object(position.w, cycle_prop_animation_until_done, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.sprite_prop.sources[0] = town_item_layout_coordinates[entry_index][0];
        body->tail.sprite_prop.sources[1] = town_item_layout_coordinates[entry_index][1];
        body->tail.sprite_prop.sources[2] = town_item_layout_coordinates[entry_index][2];
        if (object_type == 0x17) {
            display_data = object->sprite;
            alt_display_flags = display_data->flags;
            display_data->tpage_abr = BLEND_ADD;
            display_data->flags = alt_display_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        }
        break;

    case 17:
        position.w[0] = (x << 22) + 0x200000;
        position.w[1] = (y_or_state << 22) + 0x200000;
        position.h[5] = query_lowered_transform_position(position.w);
        object = create_town_prop_graphic_object(position.w, advance_actor_animation_pose, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.pose_prop.base_height = position.h[5];
        break;

    default:
        return;
    }

    name_buffer = yorozu_prop_name_buffers + (object_type * 0x82);
    strcpy(name_buffer, yorozu_item_record_table_ptr[0][object_type].text_08);
    entry_index = strlen(name_buffer);
    name_buffer[entry_index] = 0x11;
    entry_index++;
    name_buffer[entry_index] = 1;
    /* Every prop record keeps its script at the same place. */
    body->creation_argument = (s32)name_buffer;
    init_scene_node_mode_1(&body->collider.head, object->position, &yorozu_prop_collision_bounds[yorozu_prop_bounds_indices[object_type]]);
}
