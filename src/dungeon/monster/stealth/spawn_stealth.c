#include "dungeon/monster/stealth_frames.h"
#include "shared/entity.h"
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
#include "dungeon/monster/stealth.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"

/* Creates Stealth with frames at stealth_direction_frames. With no flag set, one in four starts semi-transparent with
 * another palette, its node unlinked. */
ActorRecord *spawn_stealth(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 spawn_side;
    s32 visibility_roll;
    ObjectNodeHeader *node;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ActorRecord *actor;
    ObjectNodeHeader *object;
    ActorRecord *spawned_actor;

    spawned_actor = 0;
    visibility_roll = 1;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        spawned_actor = NODE_BODY(object);
        object->update_callback = update_entity_callbacks_and_floor;
        spawned_actor->creature.species = MONSTER_STEALTH;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->tile_y = tile_y;
        actor = spawned_actor;
        sprite->frameTable = stealth_direction_frames;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_x = tile_x;
        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            spawned_actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            spawned_actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            spawned_actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = stealth_sleep_direction_frames;
                }
            }
            visibility_roll = generate_random_value() & 3;
        }
        initialize_actor_sprite_and_animation(object, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = dispatch_monster_actions_with_special;
        actor->action_data.halves.low = STEALTH_REVEAL_INACTIVE;
        if (visibility_roll != 0) {
            actor->action_data.halves.high = STEALTH_VISIBLE;
        } else {
            node = NODE_HEADER(actor);
            actor->action_data.halves.high = STEALTH_HIDDEN;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            unlink_node(node);
            retire_first_tracked_effect_by_owner(node);
        }
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }

    return spawned_actor;
}
