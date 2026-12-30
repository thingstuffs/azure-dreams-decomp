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
#include "dungeon/monster/garuda.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/garuda_frames.h"

/* Creates Garuda at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the player's
 * side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep. */
ActorRecord *spawn_garuda(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;
    ActorRecord *body;

    actor = NULL;
    node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        actor = NODE_BODY(node);
        node->update_callback = update_garuda_actor;
        actor->creature.species = MONSTER_GARUDA;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = garuda_hover_direction_frames;
        sprite->tile_x = tile_x;

        if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) == MONSTER_SPAWN_FAMILIAR) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if ((spawn_flags & MONSTER_SPAWN_SIDE_MASK) >= MONSTER_SPAWN_HELPER) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if (!(actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = garuda_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = dispatch_garuda_actions;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->height_offset.parts.high = -0x18;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
