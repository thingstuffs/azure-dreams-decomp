#include "common.h"
#include "town/map/variant_data.h"
#include "town/scene/list_setup.h"
#include "town/scene/collision.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/map/object.h"
#include "town/map/position.h"
#include "town/system/collision/collider_overlap_tests.h"
#include "town/player.h"


#include "slus/map_state.h"
#include "town/data.h"
#include "shared/dungeon_projectile_views.h"
#include "town/scene.h"
#include "engine/scene.h"

#include "town/system/collision/motion_list_colliders.h"
#include "town/player/initialize_scene_for_mode.h"

/* Initializes the town object and sets its position from the current position entry. */
void spawn_minigame_player(void) {
    TownRectangle *position_entry;
    ObjectNodeHeader *player_node;

    town_scene_init_callback = 0;
    player_node = initialize_scene_object_in_buffer(0, &scene_object_list_anchor.next, TOWN_PLAYER_NODE_WORDS);
    player_node->update_callback = &init_minigame_player_actor;
    player_node->sprite = &reference_tile_object;
    player_node->position = &view_reference_entity;
    initialize_circular_list_head();
    init_scene_list_node(&town_actor_control.collider.head, &view_reference_entity, &view_reference_bounds);
    init_town_motion_list();
    init_secondary_list_record(&town_motion_list, &view_reference_entity, &view_reference_bounds);

    position_entry = map_runtime_state.position;
    view_reference_entity.x.w.i = map_runtime_state.x_offset + position_entry->origin_x;
    view_reference_entity.y.w.i = map_runtime_state.y_offset + position_entry->origin_y;
    view_reference_entity.z.w.i = query_ground_height(&view_reference_entity);
    sync_collision_motion_xyz(&view_reference_entity);
}
