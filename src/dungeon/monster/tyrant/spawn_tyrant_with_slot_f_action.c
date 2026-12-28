#include "dungeon/monster/tyrant_frames.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/actions.h"

/* Creates Tyrant with its default frames, applies the side flags of the spawn flags (a wild one may be asleep) and
 * tries to place it on a valid tile. Returns it, or 0 without a free node. */
ActorRecord *spawn_tyrant_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *result;
    ObjectNodeHeader *object;
    ObjectPosition *motion;
    s8 saved_tile_x;
    ActorRecord *state_data;
    SpriteFrameState *part_data;
    u16 tail_flags;

    saved_tile_x = tile_x;
    result = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        result = NODE_BODY(object);
        object->update_callback = update_tyrant_actor;
        result->creature.species = MONSTER_TYRANT;
        register_node(object, project_sprite_chain);

        motion = object->position;
        motion->z.w.i = spawn_height;
        part_data = object->sprite;
        part_data->tile_y = tile_y;
        part_data->frameTable = tyrant_slot_f_direction_frames;
        part_data->tile_x = saved_tile_x;
        state_data = result;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            result->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            result->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            result->action_state_flags |= TYRANT_PLAYER_SIDE;
        } else {
            if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
                result->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
                result->creature.state_flags |= ACTOR_PLAYER_SIDE;
                result->action_state_flags |= TYRANT_PLAYER_SIDE;
            } else {
                if ((spawn_flags & -4) == 0 &&
                    !(result->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        result->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        part_data->frameTable = tyrant_slot_f_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, motion, part_data, spawn_flags);

        state_data->action_id = ACTOR_STATE_NONE;
        state_data->route_room = -1;
        state_data->action_callback.handler = tyrant_slot_f_action_callback;
        tail_flags = part_data->flags;
        tail_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part_data->flags = tail_flags;
        state_data->tail.scratch.tyrant.element = result->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(state_data, motion, part_data, result);
    }
    return result;
}
