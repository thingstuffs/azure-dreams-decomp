/* Samples nearby terrain and creates a copied-sprite travel effect for a reachable tile. */
#include "dungeon/monster/manoeva/knockback_travel_g00260.h"
#include "engine/camera.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/item.h"

/* Checks the adjacent tile's flags and whether its sampled value is below 0x200. */
s32 check_adjacent_tile_height(s16 tile_x, s16 tile_y, s32 height, s16 direction, s16 *sample_out) {
    u16 tile_flags;
    s16 sample;

    if ((get_offset_map_cell_value_and_flags(tile_x, tile_y, direction, &tile_flags) << 16) == 0) {
        return 0;
    }
    if (!(tile_flags & 0xB700)) {
        sample = sample_terrain_surface_height(
            ((tile_x + dir_step_x[direction]) << 6) + 0x20 & 0xFFE0,
            ((tile_y + dir_step_y[direction]) << 6) + 0x20 & 0xFFE0,
            height - 0x20);
        *sample_out = sample;
        if (sample < 0x200) {
            return 1;
        }
    }
    return 0;
}

/* Find a reachable target tile and create an object with the source display and context. */
/* Checks monster and resource limits, finds a reachable nearby tile, and creates a copied-sprite travel
 * effect. */
void create_knockback_travel_object(ActorRecord *owner_data, ObjectPosition *position_arg, SpriteFrameState *source_arg, ActorRecord *context_arg) {
    Vec3s world_offset;
    Vec3s local_offset;
    u16 hit;
    u16 property_flags;
    s32 direction;
    s32 trial_dir;
    s32 target_y;
    s32 target_x;
    ObjectNodeHeader *object;
    SpriteFrameState *display;
    Work *work;
    DungeonItemEntry *special_data;
    s32 offset_x_index;
    s32 owner_byte;
    s32 offset_y_index;
    u32 initial_result;

    target_y = target_x = 0;
    if (context_arg->target == dungeon_actor_ring_anchor) {
        special_data = context_arg->target->weapon;
        if (special_data != 0) {
            if (special_data->kind == 15 && special_data->subtype == 8) {
                return;
            }
        }
    }

    if (g_dungeon_status.monster_count >= 32) {
        return;
    }
    if (!find_or_retain_sprite_resource_slot(context_arg->species, 1) && !find_or_retain_sprite_resource_slot(context_arg->species, 3)) {
        return;
    }

    direction = ((context_arg->facing >> 9) + 4) & 7;
    initial_result = (u16)check_adjacent_tile_height(source_arg->tile_x, source_arg->tile_y, position_arg->z.w.i, direction, &hit) << 16;
    if (initial_result == 0) {
        for (trial_dir = 0; trial_dir < 8; trial_dir++) {
            if ((s16)check_adjacent_tile_height((s16)(source_arg->tile_x + dir_step_x[direction]),
                                   (s16)(source_arg->tile_y + dir_step_y[direction]),
                                   position_arg->z.w.i, (s16)trial_dir, &hit) != 0) {
                target_x = (u16)dir_step_x[trial_dir] + (source_arg->tile_x + (u16)dir_step_x[direction]);
                target_y = (u16)dir_step_y[trial_dir] + (source_arg->tile_y + (u16)dir_step_y[direction]);
                break;
            }
        }
        if (trial_dir >= 8) {
            return;
        }
    } else {
        target_x = source_arg->tile_x + (u16)dir_step_x[direction];
        target_y = source_arg->tile_y + (u16)dir_step_y[direction];
    }

    object = allocate_list_node(0x100, &NODE_HEADER(owner_data)->next);
    if (object == 0) {
        return;
    }

    display = object->sprite;
    work = NODE_BODY(object);
    object->update_callback = manoeva_knockback_callback_address;
    work->source = source_arg;
    work->position = position_arg;

    display->scale_y = 0x1000;
    display->scale_x = 0x1000;
    display->color.word = 0x00808080;
    display->animation_resource = source_arg->animation_resource;
    display->clut = source_arg->clut;

    offset_x_index = ((g_game_work.view.camera_rotation.parts.viewAngle + context_arg->facing + 0x100) >> 8) & 0xE;
    local_offset.x = manoeva_knockback_spawn_xy_offsets[offset_x_index];
    offset_y_index = ((g_game_work.view.camera_rotation.parts.viewAngle + context_arg->facing + 0x100) >> 8) & 0xE;
    local_offset.y = manoeva_knockback_spawn_xy_offsets[offset_y_index + 1];
    local_offset.z = 0;
    project_vector_by_view_angle(&local_offset, &world_offset);

    object->position->x.w.i = position_arg->x.w.i + world_offset.x;
    object->position->y.w.i = position_arg->y.w.i + world_offset.y;
    object->position->z.w.i = position_arg->z.w.i + world_offset.z;
    select_sprite_entry(display, 0x41, 0);
    register_node(object, project_sprite_chain);

    work->facing = &context_arg->facing;
    work->ticks_left = 8;
    work->target_tile_x = target_x;
    work->target_tile_y = target_y;
    work->target_height = hit;
    property_flags = context_arg->flags14;
    work->inherited_flags = property_flags & 0x2007;
    work->source_clut = source_arg->clut;
    owner_byte = owner_data->tail.scratch.manoeva.action.parts.mode;
    work->parent_node = NODE_HEADER(context_arg);
    work->parent_actor = context_arg;
    work->owner_byte = owner_byte;

    g_dungeon_status.activity_counts.parts.pending_action_count++;

    return;
}
