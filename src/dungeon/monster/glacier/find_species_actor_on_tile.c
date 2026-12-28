#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/glacier.h"
#include "shared/monster_ids.h"






/* Finds the first entry matching both keys, the value range, and the type filter. */
ObjectNodeHeader *find_wall_or_rock_on_tile(ActorRecord *body, u16 key_a, u16 key_b, s16 range_center) {
    void *head = body;

    body = NODE_BODY(body->creature.next_actor_header);
    while (body != head) {
        SpriteFrameState *node_data = NODE_HEADER(body)->sprite;
        ObjectNodeHeader *entry = NODE_HEADER(body);
        s16 node_value;

        if ((node_data->tile_x == key_a) &&
            (node_data->tile_y == key_b) &&
            (node_value = body->creature.ground_height, node_value <= range_center + 0x20) &&
            (node_value >= range_center - 0x20) &&
            (body->creature.species >= MONSTER_WALL_OF_FIRE && body->creature.species <= MONSTER_ROCK)) {
            return entry;
        }
        body = NODE_BODY(body->creature.next_actor_header);
    }
    return NULL;
}
