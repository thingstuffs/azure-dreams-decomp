#include "shared/town_object.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "town/map/resource.h"
#include "town/map/yorozu_props.h"
#include "shared/dir_step.h"
#include "town/scene/list_setup.h"
#include "shared/game_work.h"
#include "town/person/position.h"
#include "sdk/libc.h"
#include "engine/item.h"
#include "engine/script/opcodes.h"
#include "town/map.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/map/object.h"

static inline s32 prop_tile_center(s32 tile) {
    return tile * WORLD_UNITS(TILE_SIZE) + WORLD_UNITS(TILE_SIZE / 2);
}

/* town_map_mod_yorozu_item: Builds a shop layout item by type: fills map tiles or places props; most single props
 * also get a name script and a collider. */
void town_map_mod_yorozu_item(s16 *tile_data, s16 object_type, s32 tile_pair_index) {
    ObjectPosition position;
    s16 direction;
    s16 pair_index = tile_pair_index;
    s32 x;
    s32 y;
    ObjectNodeHeader *object;
    TownObjectRecord *body;
    s32 *variant_row;
    s32 part_index;
    s32 variant_part_or_script_end;
    SpriteFrameState *prop_sprite;
    u8 *prop_script;
    variant_part_or_script_end = 0;
    x = tile_data[0] + 8;
    y = tile_data[1] + 8;
    position.z.v = WORLD_UNITS(-128);
    switch (object_type) {
    case TILE_PAIR_FIXED:
    case TILE_PAIR_BY_HOME:
        fill_wrapped_tile_pair(x, y, object_type, pair_index);
        return;

    case 8:
        fill_wrapped_four_by_four_grid((s16)x, y, pair_index);
        return;

    case 16:
        variant_part_or_script_end++;

    /* fallthrough */
    case 15:
        variant_part_or_script_end++;

    /* fallthrough */
    case 14:
        direction = tile_data[3];
        if (direction < 2) {
            x++;
        }
        if (direction == 1) {
            y++;
        }
        position.x.v = WORLD_UNITS(tile_origin(x) - dir_step_y[direction * 2] * 8);
        position.y.v = WORLD_UNITS(tile_origin(y) + dir_step_x[direction * 2] * 8);
        position.z.v = 0;
        variant_row = yorozu_cycling_prop_mesh_pairs[variant_part_or_script_end];
        object = create_positioned_visual_object(&position, toggle_prop_mesh_on_interaction,
                                                 direction * ANGLE_QUARTER_TURN, *variant_row);
        body = NODE_BODY(object);
        body->tail.mesh_prop.mesh_indices = variant_row;
        break;

    case 6:
        variant_part_or_script_end++;

    /* fallthrough */
    case 7:
        position.x.v = WORLD_UNITS(tile_origin(x));
        position.y.v = WORLD_UNITS(tile_origin(y));
        position.z.v = WORLD_UNITS(-8);
        for (part_index = 1; part_index >= 0; part_index--) {
            create_positioned_visual_object(&position, noop_effect_callback, 0,
                                            yorozu_paired_prop_meshes[variant_part_or_script_end][part_index]);
        }
        return;

    case 9:
        position.x.v = WORLD_UNITS(tile_origin(x));
        position.y.v = WORLD_UNITS(tile_origin(y));
        position.z.v = WORLD_UNITS(-8);
        for (variant_part_or_script_end = 3; variant_part_or_script_end >= 0; variant_part_or_script_end--) {
            create_positioned_visual_object(&position, noop_effect_callback, 0,
                                            yorozu_multi_part_prop_meshes[variant_part_or_script_end]);
        }
        position.x.v = WORLD_UNITS(tile_origin(x)) + WORLD_UNITS(256);
        position.y.v = WORLD_UNITS(tile_origin(y)) + WORLD_UNITS(352);
        position.z.w.i = 0;
        object =
            create_town_prop_graphic_object(&position, noop_effect_callback, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        object->sprite->depth_bias = 24;
        break;

    case 4:
    case 10:
    case 17:
    case 30:
    case 31:
        position.x.v = prop_tile_center(x);
        position.y.v = prop_tile_center(y);
        position.z.w.i = query_ground_height(&position);
        if (position.z.v > 0) {
            position.z.v = 0;
        }
        object =
            create_town_prop_graphic_object(&position, noop_effect_callback, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        if (object_type == 10) {
            prop_sprite = object->sprite;
            prop_sprite->depth_bias = 32;
        }
        break;

    case 20:
        variant_part_or_script_end++;

    /* fallthrough */
    case 19:
        variant_part_or_script_end++;

    /* fallthrough */
    case 22:
        variant_part_or_script_end++;

    /* fallthrough */
    case 5:
        variant_part_or_script_end++;

    /* fallthrough */
    case 3:
        position.x.v = prop_tile_center(x);
        position.y.v = prop_tile_center(y);
        position.z.w.i = query_ground_height(&position);
        object =
            create_town_prop_graphic_object(&position, cycle_prop_animation, yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.sprite_prop.sources[0] = yorozu_toggle_prop_sprite_sources[variant_part_or_script_end][0];
        body->tail.sprite_prop.sources[1] = yorozu_toggle_prop_sprite_sources[variant_part_or_script_end][1];
        if (object_type == 19) {
            prop_sprite = object->sprite;
            prop_sprite->tpage_abr = 0;
            prop_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        }
        break;

    case 21:
        variant_part_or_script_end++;

    /* fallthrough */
    case 23:
        position.x.v = prop_tile_center(x);
        position.y.v = prop_tile_center(y);
        position.z.w.i = query_ground_height(&position);
        object = create_town_prop_graphic_object(&position, cycle_prop_animation_until_done,
                                                 yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.sprite_prop.sources[0] = yorozu_staged_prop_sprite_sources[variant_part_or_script_end][0];
        body->tail.sprite_prop.sources[1] = yorozu_staged_prop_sprite_sources[variant_part_or_script_end][1];
        body->tail.sprite_prop.sources[2] = yorozu_staged_prop_sprite_sources[variant_part_or_script_end][2];
        if (object_type == 23) {
            prop_sprite = object->sprite;
            prop_sprite->tpage_abr = BLEND_ADD;
            prop_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        }
        break;

    case 18:
        position.x.v = prop_tile_center(x);
        position.y.v = prop_tile_center(y);
        position.z.w.i = query_ground_height(&position);
        object = create_town_prop_graphic_object(&position, update_actor_animation_pose,
                                                 yorozu_prop_sprite_sources[object_type]);
        body = NODE_BODY(object);
        body->tail.pose_prop.base_height = position.z.w.i;
        break;

    default:
        return;
    }

    prop_script = yorozu_prop_name_buffers + (object_type * 0x82);
    strcpy(prop_script, yorozu_item_record_table_ptr[0][object_type].description);
    variant_part_or_script_end = strlen(prop_script);
    prop_script[variant_part_or_script_end] = SCRIPT_OP_WAIT_BUTTON;
    variant_part_or_script_end++;
    prop_script[variant_part_or_script_end] = SCRIPT_OP_END_MESSAGE;
    /* Every prop record keeps its script at the same place. */
    body->creation_argument.script = prop_script;
    init_scene_node_mode_1(&body->collider.head, object->position,
                           &yorozu_prop_collision_bounds[yorozu_prop_bounds_indices[object_type]]);
}
