/* Manoeva's split: sends a copy to a free tile nearby. */
#include "dungeon/monster/manoeva/manoeva_split_launch.h"
#include "engine/camera.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/manoeva.h"
#include "shared/actor_property_flags.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/item.h"
#include "dungeon/level/generation_cell.h"

/* Returns 1 if the next tile in the direction has a floor and is unoccupied, not blocked and not hover-only, else 0.
 * Stores the floor height it samples. */
s16 check_adjacent_tile_height(s16 tile_x, s16 tile_y, s32 height, s16 direction, s16 *sample_out) {
    u16 tile_flags;
    s16 sample;

    if (get_offset_map_cell_value_and_flags(tile_x, tile_y, direction, &tile_flags) == CELL_KIND_EMPTY) {
        return 0;
    }
    if (!(tile_flags & (TILE_OCCUPANT_COUNT_MASK | TILE_BLOCKED | TILE_HOVER_ONLY))) {
        sample = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[direction]),
                                               tile_center(tile_y + dir_step_y[direction]),
                                               height - HEIGHT_STEP);
        *sample_out = sample;
        if (sample < TERRAIN_NO_FLOOR) {
            return 1;
        }
    }
    return 0;
}

/* Launches Manoeva's split: a copy flies to a free tile to become another Manoeva. Not if its target is the player
 * holding the Vital Sword, or at 32 monsters. */
void launch_manoeva_split_if_allowed(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                     ActorRecord *actor) {
    Vec3s world_offset;
    Vec3s local_offset;
    s16 target_height;
    u16 property_flags;
    s32 direction;
    s32 trial_dir;
    s32 target_y;
    s32 target_x;
    ObjectNodeHeader *object;
    SpriteFrameState *display;
    ManoevaSplitBody *travel_body;
    DungeonItemEntry *target_weapon;
    s32 offset_x_index;
    s32 transform_mode;
    s32 offset_y_index;
    u32 initial_result;

    target_y = target_x = 0;
    if (actor->creature.target == &dungeon_player_actor->actor) {
        target_weapon = actor->creature.target->creature.weapon;
        if (target_weapon != NULL) {
            if (target_weapon->kind == ITEM_KIND_SWORD && target_weapon->subtype == ITEM_VITAL_SWORD) {
                return;
            }
        }
    }

    if (g_dungeon_status.monster_count >= FLOOR_MONSTER_LIMIT) {
        return;
    }
    if (!find_or_retain_sprite_resource_slot(actor->creature.species, MONSTER_SLOT_FLOOR) &&
        !find_or_retain_sprite_resource_slot(actor->creature.species, MONSTER_SLOT_FAMILIAR)) {
        return;
    }

    direction = ((actor->creature.facing >> DIRECTION_SHIFT) + DIRECTION_HALF_TURN) & DIRECTION_MASK;
    initial_result = check_adjacent_tile_height(source_sprite->tile_x, source_sprite->tile_y, origin->z.w.i, direction,
                                                &target_height)
                     << 16;
    if (initial_result == 0) {
        for (trial_dir = 0; trial_dir < DIRECTION_COUNT; trial_dir++) {
            if (check_adjacent_tile_height(source_sprite->tile_x + dir_step_x[direction],
                                           source_sprite->tile_y + dir_step_y[direction],
                                           origin->z.w.i, trial_dir, &target_height) != 0) {
                target_x = (u16)dir_step_x[trial_dir] + (source_sprite->tile_x + (u16)dir_step_x[direction]);
                target_y = (u16)dir_step_y[trial_dir] + (source_sprite->tile_y + (u16)dir_step_y[direction]);
                break;
            }
        }
        if (trial_dir >= DIRECTION_COUNT) {
            return;
        }
    } else {
        target_x = source_sprite->tile_x + (u16)dir_step_x[direction];
        target_y = source_sprite->tile_y + (u16)dir_step_y[direction];
    }

    object = alloc_list_node(NODE_ANIMATION, &NODE_HEADER(body)->next);
    if (object == NULL) {
        return;
    }

    display = object->sprite;
    travel_body = NODE_BODY(object);
    object->update_callback = update_manoeva_split_and_spawn_child;
    travel_body->source = source_sprite;
    travel_body->source_position = origin;

    display->scale_x = display->scale_y = ONE;
    display->color.word = COLOR_NEUTRAL;
    display->animation_resource = source_sprite->animation_resource;
    display->clut = source_sprite->clut;

    offset_x_index = VIEW_DIRECTION(actor->creature.facing);
    local_offset.x = manoeva_split_spawn_xy_offsets[offset_x_index * 2];
    offset_y_index = VIEW_DIRECTION(actor->creature.facing);
    local_offset.y = manoeva_split_spawn_xy_offsets[offset_y_index * 2 + 1];
    local_offset.z = 0;
    project_vector_by_view_angle(&local_offset, &world_offset);

    object->position->x.w.i = origin->x.w.i + world_offset.x;
    object->position->y.w.i = origin->y.w.i + world_offset.y;
    object->position->z.w.i = origin->z.w.i + world_offset.z;
    select_sprite_entry(display, MANOEVA_FRAGMENT_GROUP, 0);
    register_node(object, project_sprite_chain);

    travel_body->facing = &actor->creature.facing;
    travel_body->ticks_left = 8;
    travel_body->target_tile_x = target_x;
    travel_body->target_tile_y = target_y;
    travel_body->target_height = target_height;
    property_flags = actor->creature.property_flags;
    travel_body->inherited_flags = property_flags & (ACTOR_BASE_PLAYER_SIDE | ACTOR_ELEMENT_MASK);
    travel_body->source_clut = source_sprite->clut;
    transform_mode = body->tail.scratch.manoeva.transform_mode;
    travel_body->parent_node = NODE_HEADER(actor);
    travel_body->parent_actor = actor;
    travel_body->parent_transform_mode = transform_mode;

    g_dungeon_status.activity_counts.parts.pending_action_count++;
}
