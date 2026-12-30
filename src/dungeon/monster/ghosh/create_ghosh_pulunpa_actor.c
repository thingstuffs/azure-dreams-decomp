#include "engine/node.h"
#include "dungeon/monster/ghosh/entries.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/animation.h"
#include "slus/data.h"
struct ObjectNodeHeader;
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/level/map_cell_flags.h"

/* Creates Ghosh's Pulunpa over the supplied tile, 24 units higher and moved -16 on X and Y, and keeps its node. */
void create_ghosh_pulunpa_actor(u16 x, u16 y, s32 z) {
    u8 saved_x = x;
    u8 saved_y = y;
    ObjectNodeHeader *node;
    ActorRecord *actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    u8 *facing_frames;

    node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        actor->creature.species = MONSTER_PULUNPA;
        node->update_callback = update_facing_sprite_actor;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = z - 24;
        sprite = node->sprite;
        sprite->frameTable = ghosh_pulunpa_direction_frames;
        sprite->tile_x = saved_x;
        sprite->tile_y = saved_y;
        sprite->depth_bias = -4;
        init_actor_sprite_and_animation(node, position, sprite, 0);
        actor->creature.facing = ANGLE_STEP;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        position->x.w.i -= 16;
        position->y.w.i -= 16;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        ghosh_pulunpa_node = node;
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
    }
}
