#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/saber.h"
#include "dungeon/effect/screen.h"
#include "shared/monster_ids.h"




/*
 * Scans the actor ring at the target tile and height, preparing an attack for each entry outside
 * classes 0x33-0x36.
 */
void prepare_attack_on_actors_on_tile(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height)
{
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = cursor;
    ActorRecord *actor = head;
    SpriteFrameState *sprite;

    sprite = NODE_HEADER(head)->sprite;
    cursor = NODE_BODY(actor->next_actor_header);
    while (cursor != head) {
        SpriteFrameState *tile = NODE_HEADER(cursor)->sprite;
        ObjectPosition *height_data = NODE_HEADER(cursor)->position;
        s16 height;

        if ((tile->tile_x == (match_x & 0xFFFF)) &&
            (tile->tile_y == (match_y & 0xFFFF)) &&
            (height = height_data->z.w.i, height <= target_height + 0x38) &&
            (height > target_height - 0x38) &&
            (cursor->species < MONSTER_WALL_OF_FIRE || cursor->species > MONSTER_ROCK)) {
            actor->accuracy = ACCURACY_NORMAL;
            actor->attack_bonus =
                (actor->current_attack * 3) >> 1;
            prepare_directional_attack(actor, sprite,
                          actor->facing, 1, 0);
        }
        cursor = NODE_BODY(cursor->next_actor_header);
    }
}
