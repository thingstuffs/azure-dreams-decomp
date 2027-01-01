/* Creates the scripted Kewne object of the encounter. */
#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/actor/animation.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "dungeon/level/map_cell_flags.h"

/* Extracts flag 0x2000 from the supplied word. */
static __inline__ u16 player_side_flag(u32 flags) {
    return flags & ACTOR_PLAYER_SIDE;
}

/* Create Kewne for the scene, remove him from tile occupancy and the turn order, and save his node for the script. */
void create_scripted_kewne_actor(void) {
    s32 player_side;
    s32 cell_x;
    s32 cell_y;
    ObjectNodeHeader *object;
    s32 cell_mask;
    s32 origin_x;
    s32 origin_y;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        u8 *facing_frames;

        actor = NODE_BODY(object);
        object->update_callback = &update_kewne_scene_and_town_return;
        actor->creature.species = MONSTER_KEWNE;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i =
            scene_object_list_anchor.position->z.w.i;
        sprite = object->sprite;
        origin_x = reference_tile_object.tile_x;
        sprite->tile_x = origin_x - 1;
        origin_y = reference_tile_object.tile_y;
        sprite->frameTable = beldo_slow_bob_direction_frames;
        sprite->tile_y = origin_y + 7;
        init_actor_sprite_and_animation(object, position, sprite, 0);
        actor->creature.facing = 3 * ANGLE_QUARTER_TURN;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(3 * ANGLE_QUARTER_TURN)], 0);
        sprite->scale_x = sprite->scale_y = ONE;
        actor->creature.state_flags |= ACTOR_HOVERING;
        actor->action_work.height = 0;
        player_side = player_side_flag(actor->creature.state_flags);
        actor->height_offset.w.i = HOVER_HEIGHT;
        cell_x = sprite->tile_x;
        cell_y = sprite->tile_y;
        cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (player_side) {
            cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(cell_x, cell_y, cell_mask);
        unlink_entity_node(actor);
        beldo_script_node = object;
        *(u32 *)&object->update_callback |= NODE_CALLBACK_RUNS;
    }
}
