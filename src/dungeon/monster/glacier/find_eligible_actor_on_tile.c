#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/glacier.h"

/* Find the first eligible entry matching both object filters within 32 units of the target height. */
/* Returns the node of the first other eligible actor on the tile within 32 height units, skipping walls and rocks, or
 * 0. */
ObjectNodeHeader *find_eligible_actor_on_tile(ActorRecord *cursor, s32 wanted_24, s32 wanted_25, s32 height_center)
{
    ObjectNodeHeader *entry;
    s32 target_height;
    ActorRecord *sentinel;
    s32 min_height;
    s32 tile_y;
    s32 scratch;
    s32 tile_x;
    SpriteFrameState *object;
    s16 height;

    sentinel = cursor;
    tile_x = wanted_24;
    tile_y = wanted_25;
    cursor = NODE_BODY(cursor->creature.next_actor_header);
    if (cursor != sentinel) {
        scratch = height_center << 0x10;
        target_height = scratch >> 0x10;
        min_height = target_height - 0x20;
        do {
            ActorRecord *actor = cursor;
            object = NODE_HEADER(cursor)->sprite;
            entry = NODE_HEADER(cursor);
            if ((object->tile_x == (tile_x & 0xFFFF)) &&
                (object->tile_y == (tile_y & 0xFFFF)) &&
                (height = actor->creature.ground_height,
                 height <= target_height + 0x20) &&
                (height >= min_height) &&
                ((u32)(actor->creature.species - MONSTER_WALL_OF_FIRE) >= 4U)) {
                scratch = check_actor_targetable(actor);
                scratch <<= 0x10;
                if (scratch != 0) {
                    return entry;
                }
            }
            cursor = NODE_BODY(cursor->creature.next_actor_header);
        } while (cursor != sentinel);
    }

    return 0;
}
