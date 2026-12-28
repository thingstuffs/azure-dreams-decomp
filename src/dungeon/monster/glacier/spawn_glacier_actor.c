#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"





#include "dungeon/monster/glacier.h"
#include "dungeon/monster/glacier_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Spawn the overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Glacier with default frames at glacier_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_glacier(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 flags0;
    s32 flags1;
    ActorRecord *result;
    ObjectNodeHeader *object;
    ObjectPosition *part0;
    SpriteFrameState *part1;
    ActorRecord *result_copy;

    result = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        void *handler;

        result = NODE_BODY(object);
        object->update_callback = update_glacier_actor;
        result->creature.species = MONSTER_GLACIER;
        register_node(object, project_sprite_chain);

        part0 = object->position;
        handler = glacier_direction_frames;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        part1->tile_y = tile_y;
        result_copy = result;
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
        } else if ((flags & -4) == 0) {
            if ((result->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                if ((generate_random_value() & 1) != 0) {
                    set_or_clear_actor_status_slot(result, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    part1->frameTable = glacier_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(object, part0, part1, flags);
        result_copy->action_id = ACTOR_STATE_NONE;
        result_copy->route_room = -1;
        result_copy->action_callback.handler = update_glacier_actor_behavior;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }
    return result;
}
