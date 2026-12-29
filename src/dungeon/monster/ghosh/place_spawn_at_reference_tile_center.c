#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Points the camera at the center of the player's tile, at the player's ground height, if the player is within 192
 * units of it on both axes. */
void target_camera_at_reference_tile_center(void) {
    start_camera_tracking_of_point_if_near(
        /* BUG: The anchor is a node itself, so one header too much is taken off. Harmless: the camera only tests the
         * remove flag of this node. */
        NODE_HEADER(&scene_object_list_anchor),
        tile_origin(reference_tile_object.tile_x) | TILE_SIZE / 2,
        tile_origin(reference_tile_object.tile_y) | TILE_SIZE / 2,
        dungeon_player_actor->actor.creature.ground_height,
        1,
        0x400
        );
}
