#include "shared/actor_status_ids.h"
#include "dungeon/monster/spawn_slots.h"

#include "common.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/killer.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/monster/dragon.h"

/* Allocate and initialize a dungeon node with the supplied setup and placement. */
/* Creates Killer with default frames at killer_slot_d_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_killer_slot_d(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        node->update_callback = update_monster_motion_and_facing;
        actor->species = MONSTER_KILLER;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = killer_slot_d_direction_frames;
        sprite->tile_x = tile_x;

        if ((flags & 3) == 1) {
            actor->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            actor->flags1C |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if ((flags & 3) >= 2) {
            actor->flags14 |= ACTOR_CLASS_ENABLED;
            actor->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((flags & ~3) == 0) {
            if (!(actor->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    actor->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    sprite->frameTable = killer_slot_d_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = update_killer_behavior;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
