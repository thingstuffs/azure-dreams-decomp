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
 * Spawns a Saber actor on its 0x112 node: sets its default frames, applies the side flags the low
 * two bits of the spawn flags select (or a random sleep status when none are set), then moves it
 * to a valid tile.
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
        result->species = MONSTER_SABER;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        handler = saber_direction_frames;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = spawn_flags & 3;
        part1->tile_y = tile_y;
        result_copy = body_storage;
        part1->frameTable = handler;
        part1->tile_x = tile_x;

        if (kind == 1) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            flags1 |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else if (kind >= 2) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= ACTOR_CLASS_ENABLED;
            flags1 |= ACTOR_PLAYER_SIDE;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else {
            if ((spawn_flags & -4) == 0) {
                if ((result->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                    if ((generate_random_value() & 1) != 0) {
                        set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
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
