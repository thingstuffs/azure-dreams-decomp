#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/glacier.h"

/* Returns the node of the first other eligible actor on the tile within 32 height units, skipping walls and rocks, or
 * 0. */
ObjectNodeHeader *find_eligible_actor_on_tile(ActorRecord *cursor, s32 wanted_x, s32 wanted_y, s32 height_center)
{
    ObjectNodeHeader *entry;
    s32 target_height;
    ActorRecord *sentinel;
    s32 min_height;
    s32 tile_y;
    s32 shifted_height;
    s32 eligible;
    s32 tile_x;
    SpriteFrameState *sprite;
    s16 height;

    sentinel = cursor;
    tile_x = wanted_x;
    tile_y = wanted_y;
    cursor = NODE_BODY(cursor->creature.next_actor_header);
    if (cursor != sentinel) {
        shifted_height = height_center << 0x10;
        target_height = shifted_height >> 0x10;
        min_height = target_height - 0x20;
        do {
            ActorRecord *actor = cursor;
            sprite = NODE_HEADER(cursor)->sprite;
            entry = NODE_HEADER(cursor);
            if ((sprite->tile_x == (tile_x & 0xFFFF)) &&
                (sprite->tile_y == (tile_y & 0xFFFF)) &&
                (height = actor->creature.ground_height,
                 height <= target_height + 0x20) &&
                (height >= min_height) &&
                ((u32)(actor->creature.species - MONSTER_WALL_OF_FIRE) >= 4U)) {
                eligible = check_actor_targetable(actor);
                eligible <<= 0x10;
                if (eligible != 0) {
                    return entry;
                }
            }
            cursor = NODE_BODY(cursor->creature.next_actor_header);
        } while (cursor != sentinel);
    }

    return 0;
}
