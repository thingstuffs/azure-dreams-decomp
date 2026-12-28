#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kewne.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/kewne_frames.h"
#include "dungeon/actor/state_ids.h"



/* Create an entity at the given grid position and initialize its behavior and spawn flags. */
/* Creates Kewne with default frames at kewne_direction_frames, applies spawn flags, and attempts valid tile placement. */
ActorRecord *spawn_kewne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *entity;
    ObjectPosition *position;
    SpriteFrameState *placement;
    ActorRecord *actor;
    s32 spawn_mode;
    ActorRecord *entity_data;
    s8 saved_tile_x;
    s8 saved_tile_y;

    entity_data = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    entity = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (entity != 0) {
        entity_data = NODE_BODY(entity);
        entity->update_callback = update_kewne_actor;
        entity_data->creature.species = MONSTER_KEWNE;
        register_node(entity, project_sprite_chain);

        position = entity->position;
        position->z.w.i = spawn_height;
        placement = entity->sprite;
        spawn_mode = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        placement->tile_y = saved_tile_y;
        actor = entity_data;
        placement->frameTable = kewne_direction_frames;
        placement->tile_x = saved_tile_x;

        if (spawn_mode == MONSTER_SPAWN_FAMILIAR) {
            entity_data->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            entity_data->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_mode >= MONSTER_SPAWN_HELPER) {
            entity_data->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            entity_data->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & -4) == 0) {
            if (!(entity_data->creature.property_flags & ACTOR_RESIST_SLEEP)) {

                if (generate_random_value() & 1) {

                    set_or_clear_actor_status_slot(entity_data, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    placement->frameTable = kewne_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(entity, position, placement, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_kewne_actions;
        entity_data->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(actor, position, placement, entity_data);
    }
    return entity_data;
}
