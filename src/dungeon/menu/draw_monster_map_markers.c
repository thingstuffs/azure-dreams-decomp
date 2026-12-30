#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/monster_ids.h"

/* Create red markers at the owner positions of active list entries. */
void draw_monster_map_markers(void) {
    ActorRecord *node;
    SpriteFrameState *sprite;
    s32 marker_index;

    node = &dungeon_player_actor->actor;
    begin_map_marker_draw();
    marker_index = 0;
    while ((node = NODE_BODY(node->creature.next_actor_header)) != &dungeon_player_actor->actor) {
        if ((s8)node->creature.species > MONSTER_PLAYER) {
            sprite = NODE_HEADER(node)->sprite;
            create_map_marker(sprite->tile_x, sprite->tile_y, 0x202080, FLOOR_MONSTERS_VISIBLE,
                              marker_index++);
        }
    }
}
