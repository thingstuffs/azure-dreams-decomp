#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh_frames.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"


/* Create and initialize an object with offset coordinates and directional animation. */
void create_scripted_u_boat_actor(void) {
    SpriteFrameState *sprite;
    ActorRecord *object_state;
    ObjectPosition *model;
    ObjectNodeHeader *object;
    u16 sprite_flags;

    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        u8 *facing_frames;

        object_state = NODE_BODY(object);
        object_state->creature.species = MONSTER_U_BOAT;
        object_state->action_id = 0;
        object_state->action_timer = 0;
        object->update_callback = &advance_scripted_actor_motion;
        register_node(object, project_sprite_chain);
        model = object->position;
        model->z.w.i = scene_object_list_anchor.position->z.w.i;
        sprite = object->sprite;
        sprite->tile_x = reference_tile_object.tile_x + 9;
        sprite->tile_y = reference_tile_object.tile_y - 9;
        sprite->frameTable = ghosh_uboat_submerged_direction_frames;
        initialize_actor_sprite_and_animation(object, model, sprite, 0);
        object_state->tail.scratch.ghosh.progress.parts.unk_B6 = 1;
        object_state->creature.facing = ANGLE_HALF_TURN;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(ANGLE_HALF_TURN)], 0);
        sprite->scale_x = sprite->scale_y = ONE;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                      (object_state->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(object_state);
        *(u32 *)&object->update_callback |= NODE_CALLBACK_RUNS;
        create_tracked_fade_sprite(NODE_BODY(object), model, sprite);
        sprite_flags = sprite->flags;
        ghosh_scripted_actor = object;
        sprite->flags = sprite_flags | SPRITE_HIDDEN;
        retain_spawn_resource(MONSTER_U_BOAT, MONSTER_SLOT_FLOOR);
    }
}
