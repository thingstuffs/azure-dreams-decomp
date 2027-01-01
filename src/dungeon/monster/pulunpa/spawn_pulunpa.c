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

/* The low two bits of spawn_flags select the side. A value of 1 in those bits also makes Pulunpa a party member.
 * Pulunpa can start asleep only when spawn_flags is zero. */
/* Creates Pulunpa and tries to place it. With no spawn flags, a spawn variant code of 10 or more gives it the
 * alternate behavior and frames. */
ActorRecord *spawn_pulunpa(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    s32 random;
    ObjectNodeHeader *object;
    ActorRecord *spawned_actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;

    spawned_actor = NULL;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        spawned_actor = NODE_BODY(object);
        spawned_actor->creature.species = MONSTER_PULUNPA;
        register_node(object, project_sprite_chain);
        position = object->position;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_y = tile_y;
        actor = spawned_actor;
        sprite->tile_x = tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->action_callback.handler = dispatch_monster_actions_without_special;
            spawned_actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            sprite->frameTable = pulunpa_idle_direction_frames;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->action_callback.handler = dispatch_monster_actions_without_special;
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
            sprite->frameTable = pulunpa_idle_direction_frames;
        } else if ((spawn_flags & MONSTER_SPAWN_NON_SIDE_MASK) == 0) {
            if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                random = generate_random_value();
                if (random & 1) {
                    random = generate_random_value();
                    set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, (random & 0x3F) | 0x20);
                    sprite->frameTable = pulunpa_sleep_direction_frames;
                }
            }
            if (entity_spawn_variant_code < 10) {
                actor->action_callback.handler = dispatch_monster_actions_without_special;
                sprite->frameTable = pulunpa_idle_direction_frames;
            } else {
                actor->action_data.pulunpa.alternate_variant = 1;
                actor->action_callback.handler = update_pulunpa_turn;
                sprite->frameTable = pulunpa_alternate_idle_direction_frames;
            }
        } else {
            spawned_actor->action_callback.handler = dispatch_monster_actions_without_special;
            sprite->frameTable = pulunpa_idle_direction_frames;
        }

        object->update_callback = update_pulunpa_motion_and_facing;
        init_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->tail.scratch.pulunpa.recalled_slot_plus_one = 0;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
