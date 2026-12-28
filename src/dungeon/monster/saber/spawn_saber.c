#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"



#include "dungeon/monster/saber.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/*
 * Spawns a Saber at the tile, on the side the two low bits of flags choose; with flags 0 it may start asleep. Returns
 * it, or 0 if no node is free.
 */
ActorRecord *spawn_saber(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 flags0;
    s32 flags1;
    ActorRecord *result;
    ObjectNodeHeader *object;
    ObjectPosition *part0;
    SpriteFrameState *part1;
    ActorRecord *result_copy;
    void *body_storage;

    result = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        void *handler;

        body_storage = object + 1;
        result = body_storage;
        object->update_callback = update_entity_callbacks_and_floor_motion;
        result->creature.species = MONSTER_SABER;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        handler = saber_direction_frames;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        part1->tile_y = tile_y;
        result_copy = body_storage;
        part1->frameTable = handler;
        part1->tile_x = tile_x;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            flags0 = result->creature.property_flags;
            flags1 = result->creature.state_flags;
            flags0 |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            flags1 |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            result->creature.property_flags = flags0;
            result->creature.state_flags = flags1;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            flags0 = result->creature.property_flags;
            flags1 = result->creature.state_flags;
            flags0 |= ACTOR_BASE_PLAYER_SIDE;
            flags1 |= ACTOR_PLAYER_SIDE;
            result->creature.property_flags = flags0;
            result->creature.state_flags = flags1;
        } else {
            if ((spawn_flags & -4) == 0) {
                if ((result->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                    if ((generate_random_value() & 1) != 0) {
                        set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        part1->frameTable = saber_direction_frames_2;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(object, part0, part1, spawn_flags);
        result_copy->action_id = ACTOR_STATE_NONE;
        result_copy->route_room = -1;
        result_copy->action_callback.handler = saber_behavior_entry;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }
    return result;
}
