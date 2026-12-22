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

/* Creates a relocation task and updates the object's tile and height. */
void *teleport_familiar_near_player(ActorRecord *actor, s16 action_arg) {
    s16 tile_x;
    s16 tile_y;
    s32 tile_mask;
    u16 target_height;
    u16 source_height;
    u8 source_y;
    ActorRecord *task_object;
    SpriteFrameState *position;
    HeightRestoreTask *task_data;
    ObjectNodeHeader *task;
    u8 old_x;
    u8 old_y;

    task = allocate_flagged_object_node(2);
    if (task != NULL) {
        create_orbiting_teleport_effect(actor, actor_event_values[get_entity_class(actor)], action_arg, 3);
        tile_mask = 0x3000;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        position = NODE_HEADER(actor)->sprite;
        task_data = NODE_BODY(task);
        old_x = position->tile_x;
        old_y = position->tile_y;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            tile_mask = 0x300;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);
        if (find_valid_nearby_position(0, reference_tile_object.tile_x, reference_tile_object.tile_y, &tile_x, &tile_y) == 0) {
            tile_x = position->tile_x;
            source_height = actor->ground_height;
            source_y = position->tile_y;
            tile_y = source_y;
            task_data->height = source_height;
        } else {
            target_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y),
                                          actor->ground_height - 0x20);
            task_data->height = target_height;
            if ((s16)target_height >= 0x201) {
                task_data->height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y),
                                                        -0x400);
            }
        }
        position->tile_x = tile_x;
        position->tile_y = tile_y;
        actor->ground_height = task_data->height;
        task->update_callback = tick_height_restore_effect;
        task_data->target = actor;
        task_data->remaining_ticks = 0x20;
        task_data->tile_x = position->tile_x;
        task_object = task_data->target;
        task_data->tile_y = position->tile_y;
        cycle_map_cell_flags(position->tile_x, position->tile_y,
                      (task_object->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
    }
    return task;
}
