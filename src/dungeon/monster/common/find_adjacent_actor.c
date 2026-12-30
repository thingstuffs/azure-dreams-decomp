/* A second version of a neighbor search. This one does not call check_entity_interaction_compatibility in its
 * loop. */
#include "common.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/actor_target.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "shared/object_node.h"
#include "dungeon/level/movement_limits.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "shared/direction.h"

/* Check eight neighboring positions in cyclic order and return the first result that passes the direction check. */
ActorRecord *find_adjacent_actor(ActorRecord *entity, u16 x, u16 y) {
    u16 *x_offsets;
    u16 *y_offsets;
    SpriteFrameState *sprite;
    ActorRecord *candidate;
    s32 attempt;
    s32 direction;

    x_offsets = dir_step_x;
    y_offsets = dir_step_y;
    sprite = NODE_HEADER(entity)->sprite;
    direction = g_dungeon_status.turn_counter & DIRECTION_MASK;
    for (attempt = 0; attempt < DIRECTION_COUNT; attempt++, direction = (direction + 1) & DIRECTION_MASK) {
        candidate = find_eligible_actor_at_tile_and_height(
            entity, (u16)(x + x_offsets[direction]), (u16)(y + y_offsets[direction]), entity->creature.ground_height);
        if (candidate != NULL) {
            if ((check_diagonal_side_height(direction, sprite->tile_x, sprite->tile_y,
                                            entity->creature.ground_height - HEIGHT_STEP) == 0)) {
                continue;
            }
            return candidate;
        }
    }
    return NULL;
}
