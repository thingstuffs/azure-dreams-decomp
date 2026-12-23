/* Samples nearby terrain and creates a copied-sprite travel effect for a reachable tile. */
#include "dungeon/monster/manoeva/knockback_travel_g00260.h"
#include "engine/camera.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/manoeva.h"
#include "shared/actor_property_flags.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/item.h"

/* Checks the adjacent tile's flags and whether its sampled value is below 0x200. */
s32 check_adjacent_tile_height(s16 tile_x, s16 tile_y, s32 height, s16 direction, s16 *sample_out) {
    u16 tile_flags;
    s16 sample;

    if (get_offset_map_cell_value_and_flags(tile_x, tile_y, direction, &tile_flags) == 0) {
        return 0;
    }
    if (!(tile_flags & (TILE_OCCUPANT_COUNT_MASK | TILE_BLOCKED | TILE_HOVER_ONLY))) {
        sample = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[direction]),
            tile_center(tile_y + dir_step_y[direction]),
            height - 0x20);
        *sample_out = sample;
        if (sample < TERRAIN_NO_FLOOR) {
            return 1;
        }
    }
    return 0;
}

/* Find a reachable target tile and create an object with the source display and context. */
/* Checks monster and resource limits, finds a reachable nearby tile, and creates a copied-sprite travel
 * effect. */
void create_knockback_travel_object(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *source_sprite, ActorRecord *actor) {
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
    if (actor->target == dungeon_actor_ring_anchor) {
        special_data = actor->target->weapon;
        if (special_data != 0) {
            if (special_data->kind == ITEM_KIND_SWORD && special_data->subtype == 8) {
                return;
            }
        }
    }

    if (g_dungeon_status.monster_count >= 32) {
        return;
    }
    if (!find_or_retain_sprite_resource_slot(actor->species, 1) && !find_or_retain_sprite_resource_slot(actor->species, 3)) {
        return;
    }

    direction = ((actor->facing >> 9) + 4) & 7;
    initial_result = check_adjacent_tile_height(source_sprite->tile_x, source_sprite->tile_y, origin->z.w.i, direction, &hit) << 16;
    if (initial_result == 0) {
        for (trial_dir = 0; trial_dir < 8; trial_dir++) {
            if ((s16)check_adjacent_tile_height(source_sprite->tile_x + dir_step_x[direction],
                                   source_sprite->tile_y + dir_step_y[direction],
                                   origin->z.w.i, trial_dir, &hit) != 0) {
                target_x = (u16)dir_step_x[trial_dir] + (source_sprite->tile_x + (u16)dir_step_x[direction]);
                target_y = (u16)dir_step_y[trial_dir] + (source_sprite->tile_y + (u16)dir_step_y[direction]);
                break;
            }
        }
        if (trial_dir >= 8) {
            return;
        }
    } else {
        target_x = source_sprite->tile_x + (u16)dir_step_x[direction];
        target_y = source_sprite->tile_y + (u16)dir_step_y[direction];
    }

    object = allocate_list_node(0x100, &NODE_HEADER(body)->next);
    if (object == 0) {
        return;
    }

    display = object->sprite;
    work = NODE_BODY(object);
    object->update_callback = manoeva_knockback_callback_address;
    work->source = source_sprite;
    work->position = origin;

    display->scale_x = display->scale_y = ONE;
    display->color.word = COLOR_NEUTRAL;
    display->animation_resource = source_sprite->animation_resource;
    display->clut = source_sprite->clut;

    offset_x_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 8) & 0xE;
    local_offset.x = manoeva_knockback_spawn_xy_offsets[offset_x_index];
    offset_y_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 8) & 0xE;
    local_offset.y = manoeva_knockback_spawn_xy_offsets[offset_y_index + 1];
    local_offset.z = 0;
    project_vector_by_view_angle(&local_offset, &world_offset);

    object->position->x.w.i = origin->x.w.i + world_offset.x;
    object->position->y.w.i = origin->y.w.i + world_offset.y;
    object->position->z.w.i = origin->z.w.i + world_offset.z;
    select_sprite_entry(display, 0x41, 0);
    register_node(object, project_sprite_chain);

    work->facing = &actor->facing;
    work->ticks_left = 8;
    work->target_tile_x = target_x;
    work->target_tile_y = target_y;
    work->target_height = hit;
    property_flags = actor->flags14;
    work->inherited_flags = property_flags & (ACTOR_CLASS_ENABLED | ACTOR_ELEMENT_MASK);
    work->source_clut = source_sprite->clut;
    owner_byte = body->tail.scratch.manoeva.action.parts.mode;
    work->parent_node = NODE_HEADER(actor);
    work->parent_actor = actor;
    work->owner_byte = owner_byte;

    g_dungeon_status.activity_counts.parts.pending_action_count++;

}
