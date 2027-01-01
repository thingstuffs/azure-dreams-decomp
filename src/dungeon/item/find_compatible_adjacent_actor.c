#include "common.h"
#include "dungeon/player/object.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Returns the first valid candidate found while checking eight neighboring positions. */
ActorRecord *find_compatible_adjacent_actor(ActorRecord *entity, u16 x, u16 y) {
    u16 *x_offsets;
    u16 *y_offsets;
    SpriteFrameState *sprite;
    ActorRecord *entity_ptr;
    u16 origin_x;
    u16 origin_y;
    ActorRecord *candidate;
    s32 attempt;
    s32 direction;

    entity_ptr = entity;
    origin_x = x;
    origin_y = y;
    x_offsets = dir_step_x;
    y_offsets = dir_step_y;
    sprite = NODE_HEADER(entity_ptr)->sprite;
    direction = g_dungeon_status.turn_counter & DIRECTION_MASK;
    for (attempt = 0; attempt < DIRECTION_COUNT; attempt++, direction = (direction + 1) & DIRECTION_MASK) {
        candidate = find_eligible_actor_at_tile_and_height(entity_ptr, (u16)(origin_x + x_offsets[direction]),
                                                           (u16)(origin_y + y_offsets[direction]),
                                                           entity_ptr->creature.ground_height);
        if (candidate != NULL && (check_entity_interaction_compatibility(entity_ptr, candidate) != 0)) {
            if ((check_diagonal_side_height(direction, sprite->tile_x, sprite->tile_y,
                                            entity_ptr->creature.ground_height - HEIGHT_STEP) == 0)) {
                continue;
            }
            entity_ptr = entity;
            return candidate;
        }
    }
    return NULL;
}
