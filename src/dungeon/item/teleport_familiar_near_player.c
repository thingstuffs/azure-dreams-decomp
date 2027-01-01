#include "shared/object_node.h"
#include "engine/entity.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/data.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Puts an actor on a free tile near the player, or leaves it on its own when there is none, and creates the task that
 * sets its ground height again after 32 ticks. */
ObjectNodeHeader *teleport_familiar_near_player(ActorRecord *actor, s16 familiar_slot) {
    s16 tile_x;
    s16 tile_y;
    s32 tile_mask;
    s16 target_height;
    u16 source_height;
    u8 source_y;
    ActorRecord *target_actor;
    SpriteFrameState *actor_sprite;
    HeightRestoreTask *task_data;
    ObjectNodeHeader *task;
    u8 old_x;
    u8 old_y;

    task = alloc_flagged_object_node(NODE_SPRITE);
    if (task != NULL) {
        create_orbiting_teleport_effect(actor, teleport_hue_by_class[get_entity_class(actor)], familiar_slot,
                                        TELEPORT_RELOCATE);
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor_sprite = NODE_HEADER(actor)->sprite;
        task_data = NODE_BODY(task);
        old_x = actor_sprite->tile_x;
        old_y = actor_sprite->tile_y;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);
        if (find_valid_nearby_position(NULL, reference_tile_object.tile_x, reference_tile_object.tile_y, &tile_x,
                                       &tile_y) == 0) {
            tile_x = actor_sprite->tile_x;
            source_height = actor->creature.ground_height;
            source_y = actor_sprite->tile_y;
            tile_y = source_y;
            task_data->height = source_height;
        } else {
            target_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y),
                                                          actor->creature.ground_height - HEIGHT_STEP);
            task_data->height = target_height;
            if (target_height > TERRAIN_NO_FLOOR) {
                task_data->height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y),
                                                                  TERRAIN_FROM_TOP);
            }
        }
        actor_sprite->tile_x = tile_x;
        actor_sprite->tile_y = tile_y;
        actor->creature.ground_height = task_data->height;
        task->update_callback = tick_height_restore_effect;
        task_data->target = actor;
        task_data->remaining_ticks = 32;
        task_data->tile_x = actor_sprite->tile_x;
        target_actor = task_data->target;
        task_data->tile_y = actor_sprite->tile_y;
        set_tile_flags_or_count_occupant(actor_sprite->tile_x, actor_sprite->tile_y,
                                         (target_actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
    }
    return task;
}
