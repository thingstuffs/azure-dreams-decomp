#include "shared/entity.h"
#include "engine/node/registration.h"
#include "common.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/actor.h"
#include "engine/node.h"
#include "dungeon/data.h"

void initialize_actor_sprite_and_animation();
s32 func_80173C30(void);

/* Create a dungeon entity and initialize its state and placement. */
/* Creates Beldo and two attached sprites above the player's height, restores sprite scale, and starts its
 * effect. */
void *spawn_beldo_at_tile(s16 entity_id, s32 tile_x, s16 tile_y, u16 initial_height) {
    ActorRecord *entity_state = NULL;
    s16 saved_tile_x;
    s16 saved_height;
    s16 saved_tile_y;
    u16 saved_tile_1c;
    u16 saved_tile_1e;
    SpriteFrameState *tile_state;
    ObjectPosition *position;
    ObjectNodeHeader *entity;

    saved_tile_x = tile_x;
    saved_height = initial_height;
    saved_tile_y = tile_y;
    entity = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (entity != NULL) {
        entity_state = NODE_BODY(entity);
        beldo_active_entity = entity;
        entity->update_callback = &update_actor_movement_and_height;
        entity_state->species = MONSTER_BELDO;
        register_node(entity, project_sprite_chain);
        position = entity->position;
        position->z.w.i = saved_height;
        tile_state = entity->sprite;
        tile_state->tile_x = saved_tile_x;
        tile_state->tile_y = saved_tile_y;
        tile_state->frameTable = beldo_frame_set_1;
        entity_state->unk_9E = 0;
        initialize_actor_sprite_and_animation(entity, position, tile_state, entity_id);
        entity_state->action_id = 0xFF;
        entity_state->route_room = -1;
        entity_state->unk_8C.handler = &update_beldo_turn_action;
        entity_state->flags1C = (entity_state->flags1C | 0x40000);
        tile_state->tpage_abr = 0x20;
        tile_state->flags = (u16) (tile_state->flags | 0xC);
        try_move_actor_to_valid_position(entity_state, position, tile_state, entity_state);
        position->z.w.i = view_reference_entity.z.w.i;
        position->velocity_z.w.i = (s16) (position->z.w.i - 0x20);
        position->z.w.i = (u16) (position->z.w.i - 0x190);
        saved_tile_1c = tile_state->scale_x;
        saved_tile_1e = tile_state->scale_y;
        tile_state->scale_x = 0U;
        tile_state->scale_y = 0U;
        tile_state->flags = (u16) (tile_state->flags | 0x80);
        create_attached_sprite_with_offset(entity_state, position, tile_state, 1);
        create_attached_sprite_with_offset(entity_state, position, tile_state, 2);
        tile_state->scale_x = saved_tile_1c;
        tile_state->scale_y = saved_tile_1e;
        func_80173C30();
    }
    return entity_state;
}
