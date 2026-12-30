#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/saber.h"
#include "dungeon/effect/screen.h"
#include "shared/monster_ids.h"

/*
 * For each actor on the tile near the height, walls of fire to rocks excepted, prepares an attack straight ahead with
 * a bonus of one and a half times attack.
 */
void prepare_attack_on_actors_on_tile(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height) {
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = cursor;
    ActorRecord *actor = head;
    SpriteFrameState *sprite;

    sprite = NODE_HEADER(head)->sprite;
    cursor = NODE_BODY(actor->creature.next_actor_header);
    while (cursor != head) {
        SpriteFrameState *candidate_sprite = NODE_HEADER(cursor)->sprite;
        ObjectPosition *height_data = NODE_HEADER(cursor)->position;
        s16 height;

        if ((candidate_sprite->tile_x == (match_x & 0xFFFF)) &&
            (candidate_sprite->tile_y == (match_y & 0xFFFF)) &&
            (height = height_data->z.w.i, height <= target_height + 56) &&
            (height > target_height - 56) &&
            (cursor->creature.species < MONSTER_WALL_OF_FIRE || cursor->creature.species > MONSTER_ROCK)) {
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus =
                (actor->creature.current_attack * 3) >> 1;
            prepare_directional_attack(actor, sprite,
                                       actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        }
        cursor = NODE_BODY(cursor->creature.next_actor_header);
    }
}
