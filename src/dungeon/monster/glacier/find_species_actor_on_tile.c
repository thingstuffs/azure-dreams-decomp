#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/glacier.h"
#include "shared/monster_ids.h"






/* Return the first other wall or rock node on the tile within 32 height units, or null. */
ObjectNodeHeader *find_wall_or_rock_on_tile(ActorRecord *body, u16 wanted_x, u16 wanted_y, s16 range_center) {
    void *head = body;

    body = NODE_BODY(body->creature.next_actor_header);
    while (body != head) {
        SpriteFrameState *sprite = NODE_HEADER(body)->sprite;
        ObjectNodeHeader *entry = NODE_HEADER(body);
        s16 ground_height;

        if ((sprite->tile_x == wanted_x) &&
            (sprite->tile_y == wanted_y) &&
            (ground_height = body->creature.ground_height, ground_height <= range_center + 0x20) &&
            (ground_height >= range_center - 0x20) &&
            (body->creature.species >= MONSTER_WALL_OF_FIRE && body->creature.species <= MONSTER_ROCK)) {
            return entry;
        }
        body = NODE_BODY(body->creature.next_actor_header);
    }
    return NULL;
}
