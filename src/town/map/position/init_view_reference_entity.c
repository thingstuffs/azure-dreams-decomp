#include "common.h"
#include "town/map/variant_data.h"
#include "town/scene/list_setup.h"
#include "town/scene/collision.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/map/object.h"
#include "town/map/position.h"
#include "town/scene/active_object_overlap_g00529.h"
#include "town/player.h"

struct S_8003FE78;
struct Rec_D_800FE490; 

#include "slus/map_state.h"
#include "records/Rec_D_800CFCB4.h"
#include "town/data.h"
#include "records/Rec_D_800FE490.h"
#include "shared/dungeon_projectile_views.h"
#include "town/scene.h"
#include "engine/scene.h"

#include "town/scene/secondary_object_list_g00528.h"
#include "town/player/initialize_scene_for_mode.h"

/* Initializes the town object and sets its position from the current position entry. */
void init_view_reference_entity(void) {
    ProjectileObject *object;

    town_scene_init_callback = 0;
    object = initialize_scene_object_in_buffer(0, &scene_object_list_anchor.next, 0x22);
    object->update_callback = &init_minigame_player_actor;
    object->sprite = &reference_tile_object.frame_entry;
    object->position = &view_reference_entity;
    initialize_circular_list_head();
    init_scene_list_node(&town_actor_control.collider, &view_reference_entity, &view_reference_bounds);
    init_town_motion_list();
    init_secondary_list_record(&town_motion_list, &view_reference_entity, &view_reference_bounds);
    {
        MapRuntimeState *position_data;
        TownRectangle *position_entry;

        position_data = &map_runtime_state;
        position_entry = position_data->position;
        view_reference_entity.x.w.i = (s16) (position_data->x_offset + position_entry->origin_x);
        view_reference_entity.y.w.i = (s16) (position_data->y_offset + position_entry->origin_y);
        view_reference_entity.z.w.i = query_lowered_transform_position(&view_reference_entity);
    }
    sync_collision_motion_xyz(&view_reference_entity);
}
