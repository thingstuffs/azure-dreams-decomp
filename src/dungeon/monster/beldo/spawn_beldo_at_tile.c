#include "shared/entity.h"
#include "engine/node/registration.h"
#include "common.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/actor.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/actor/animation.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"


/* Create a dungeon entity and initialize its state and placement. */
/* Creates Beldo and two attached sprites above the player's height, restores sprite scale, and starts its
 * effect. */
ActorRecord *spawn_beldo_at_tile(s16 entity_id, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *entity_state = NULL;
    s16 saved_tile_x;
    s16 saved_height;
    u16 saved_tile_1c;
    u16 saved_tile_1e;
    SpriteFrameState *tile_state;
    ObjectPosition *position;
    ObjectNodeHeader *entity;

    saved_tile_x = tile_x;
    saved_height = spawn_height;
    entity = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (entity != NULL) {
        entity_state = NODE_BODY(entity);
        beldo_active_entity = entity;
        entity->update_callback = &update_beldo_motion_and_facing;
        entity_state->creature.species = MONSTER_BELDO;
        register_node(entity, project_sprite_chain);
        position = entity->position;
        position->z.w.i = saved_height;
        tile_state = entity->sprite;
        tile_state->tile_x = saved_tile_x;
        tile_state->tile_y = tile_y;
        tile_state->frameTable = beldo_direction_frames;
        entity_state->action_count = 0;
        initialize_actor_sprite_and_animation(entity, position, tile_state, entity_id);
        entity_state->action_id = ACTOR_STATE_NONE;
        entity_state->route_room = -1;
        entity_state->action_callback.handler = &update_beldo_turn_action;
        entity_state->creature.state_flags |= ACTOR_HOVERING;
        tile_state->tpage_abr = BLEND_ADD;
        tile_state->flags = tile_state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        try_move_actor_to_valid_position(entity_state, position, tile_state, entity_state);
        position->z.w.i = view_reference_entity.z.w.i;
        position->velocity_z.w.i = position->z.w.i - 0x20;
        position->z.w.i -= 0x190;
        saved_tile_1c = tile_state->scale_x;
        saved_tile_1e = tile_state->scale_y;
        tile_state->scale_x = 0;
        tile_state->scale_y = 0;
        tile_state->flags |= SPRITE_HIDDEN;
        create_attached_sprite_with_offset(entity_state, position, tile_state, 1);
        create_attached_sprite_with_offset(entity_state, position, tile_state, 2);
        tile_state->scale_x = saved_tile_1c;
        tile_state->scale_y = saved_tile_1e;
        func_80173C30();
    }
    return entity_state;
}
