#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/monster/pulunpa_frames.h"




#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor/state_ids.h"


/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Pulunpa, selecting its normal or alternate callback and sprite table from the global spawn
 * variant. */
ActorRecord *spawn_pulunpa(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 random;
    ObjectNodeHeader *part;
    ActorRecord *work;
    ObjectPosition *coord;
    SpriteFrameState *state;
    ActorRecord *actor;

    work = 0;
    part = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (part != 0) {
        work = NODE_BODY(part);
        work->creature.species = MONSTER_PULUNPA;
        register_node(part, project_sprite_chain);
        coord = part->position;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        coord->z.w.i = spawn_height;
        state = part->sprite;
        state->tile_y = tile_y;
        actor = work;
        state->tile_x = tile_x;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            work->action_callback.handler = dispatch_monster_actions_without_special;
            work->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state->frameTable = pulunpa_frame_set_1;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            work->action_callback.handler = dispatch_monster_actions_without_special;
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE;
            state->frameTable = pulunpa_frame_set_1;
        } else if ((flags & -4) == 0) {
            if (!(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                random = generate_random_value();
                if (random & 1) {
                    random = generate_random_value();
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, (random & 0x3F) | 0x20);
                    state->frameTable = pulunpa_direction_frames;
                }
            }
            if (entity_spawn_variant_code < 10) {
                actor->action_callback.handler = dispatch_monster_actions_without_special;
                state->frameTable = pulunpa_frame_set_1;
            } else {
                actor->action_data.bytes[3] = 1;
                actor->action_callback.handler = update_pulunpa_behavior;
                state->frameTable = pulunpa_frame_set_2;
            }
        } else {
            work->action_callback.handler = dispatch_monster_actions_without_special;
            state->frameTable = pulunpa_frame_set_1;
        }

        part->update_callback = update_monster_facing_and_ground;
        initialize_actor_sprite_and_animation(part, coord, state, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->tail.scratch.pulunpa.recalled_slot_plus_one = 0;
        try_move_actor_to_valid_position(actor, coord, state, work);
    }
    return work;
}
