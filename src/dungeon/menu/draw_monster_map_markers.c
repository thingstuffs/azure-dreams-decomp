#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"

extern void create_map_marker(u8, u8, s32, s32, s32);

/* Create red markers at the owner positions of active list entries. */
void draw_monster_map_markers(void)
{
    ActorRecord *node;
    SpriteFrameState *owner;
    s32 marker_count;

    node = dungeon_actor_ring_anchor;
    begin_map_marker_draw();
    marker_count = 0;
    while ((node = NODE_BODY(node->next_actor_header)) != dungeon_actor_ring_anchor) {
        if ((s8)node->species > 0) {
            owner = NODE_HEADER(node)->sprite;
            create_map_marker(owner->tile_x, owner->tile_y, 0x202080, FLOOR_MONSTERS_VISIBLE,
                          marker_count++);
        }
    }
}
