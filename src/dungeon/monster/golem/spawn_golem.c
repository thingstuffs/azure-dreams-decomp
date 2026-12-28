#include "shared/actor_status_ids.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/golem.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/monster/golem_frames.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor/state_ids.h"






/* Creates Golem with default frames at golem_direction_frames, applies spawn flags, and attempts valid tile placement. */
ActorRecord *spawn_golem(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *result = 0;
    ObjectNodeHeader *object;
    ObjectPosition *part0;
    SpriteFrameState *part1;
    ActorRecord *result_copy;
    s16 saved_tile_x;
    s16 saved_tile_y;
    s32 kind;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        result = NODE_BODY(object);
        object->update_callback = update_golem_motion_and_facing;
        result->creature.species = MONSTER_GOLEM;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        part1->tile_y = saved_tile_y;
        result_copy = result;
        part1->frameTable = golem_direction_frames;
        part1->tile_x = saved_tile_x;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            result->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            result->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            result->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            result->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & -4) == 0 &&
                   (result->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
            if ((generate_random_value() & 1) != 0) {
                set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                part1->frameTable = golem_sleep_direction_frames;
            }
        }

        initialize_actor_sprite_and_animation(object, part0, part1, spawn_flags);
        result_copy->action_id = ACTOR_STATE_NONE;
        result_copy->route_room = -1;
        result_copy->action_callback.handler = update_golem_actor_behavior;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }
    return result;
}
