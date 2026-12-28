#include "shared/entity.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "dungeon/monster/tyrant_frames.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"

#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/tyrant/actions.h"

/* Creates a Tyrant actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_tyrant_slot_d(s16 input0, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ActorRecord *record;
    ActorRecord *body;
    s32 value;
    u16 state_flags;
    SpriteFrameState *child_0C;
    ObjectPosition *position;
    ObjectNodeHeader *allocation;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *call_a0;
    void *call_a1;

    record = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    allocation = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (allocation != NULL) {
        body = NODE_BODY(allocation);
        record = body;
        allocation->update_callback = update_tyrant_actor;
        record->creature.species = MONSTER_TYRANT;
        register_node(allocation, project_sprite_chain);
        position = allocation->position;
        position->z.w.i = spawn_height;
        child_0C = allocation->sprite;
        value = input0 & 3;
        child_0C->tile_y = saved_tile_y;
        child_0C->frameTable = tyrant_slot_d_direction_frames;
        child_0C->tile_x = saved_tile_x;
        if (value == 1) {
            state_flags = record->action_state_flags;
            record->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            record->action_state_flags = state_flags | TYRANT_PLAYER_SIDE;
            record->creature.state_flags = (record->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (value >= 2) {
            state_flags = record->action_state_flags;
            record->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            record->action_state_flags = state_flags | TYRANT_PLAYER_SIDE;
            record->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            call_a0 = allocation;
            if ((input0 & ~3) == 0) {
                if (!(record->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    call_a1 = position;
                    value = generate_random_value();
                    call_a0 = allocation;
                    if (value & 1) {
                        record->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(record, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                        child_0C->frameTable = tyrant_slot_d_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(allocation, position, child_0C, input0);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = update_dungeon_actor_behavior;
        child_0C->flags = child_0C->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        body->tail.scratch.tyrant.element = record->creature.property_flags & ACTOR_ELEMENT_MASK;
        try_move_actor_to_valid_position(body, position, child_0C, record);
    }
    return record;
}
