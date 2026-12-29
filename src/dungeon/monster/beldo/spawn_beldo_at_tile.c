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


/* Creates Beldo and two attached sprites above the player's height, restores sprite scale, and starts its
 * effect. */
ActorRecord *spawn_beldo_at_tile(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *actor = NULL;
    s16 saved_tile_x;
    s16 saved_height;
    u16 saved_scale_x;
    u16 saved_scale_y;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *entity;

    saved_tile_x = tile_x;
    saved_height = spawn_height;
    entity = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (entity != NULL) {
        actor = NODE_BODY(entity);
        beldo_active_entity = entity;
        entity->update_callback = &update_beldo_motion_and_facing;
        actor->creature.species = MONSTER_BELDO;
        register_node(entity, project_sprite_chain);
        position = entity->position;
        position->z.w.i = saved_height;
        sprite = entity->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = tile_y;
        sprite->frameTable = beldo_direction_frames;
        actor->action_count = 0;
        initialize_actor_sprite_and_animation(entity, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = &update_beldo_turn_action;
        actor->creature.state_flags |= ACTOR_HOVERING;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        try_move_actor_to_valid_position(actor, position, sprite, actor);
        position->z.w.i = view_reference_entity.z.w.i;
        position->velocity_z.w.i = position->z.w.i - 0x20;
        position->z.w.i -= 0x190;
        saved_scale_x = sprite->scale_x;
        saved_scale_y = sprite->scale_y;
        sprite->scale_x = 0;
        sprite->scale_y = 0;
        sprite->flags |= SPRITE_HIDDEN;
        create_attached_sprite_with_offset(actor, position, sprite, BELDO_PART_BRIGHTEN_FIRST);
        create_attached_sprite_with_offset(actor, position, sprite, BELDO_PART_DIM_FIRST);
        sprite->scale_x = saved_scale_x;
        sprite->scale_y = saved_scale_y;
        func_80173C30();
    }
    return actor;
}
