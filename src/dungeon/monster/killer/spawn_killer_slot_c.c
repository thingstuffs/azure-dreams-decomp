#include "dungeon/monster/dragon.h"
#include "dungeon/monster/spawn_slots.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"

#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/killer.h"
#include "dungeon/actor/state_ids.h"

typedef struct R03_80170A28_S_80170A28_2 R03_80170A28_S_80170A28_2;
typedef struct ActionState ActionState;
typedef struct ActorSprite ActorSprite;


/* Allocates and initializes a dungeon object with flags and placement parameters. */
/* Creates Killer with default frames at killer_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_killer_slot_c(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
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
        node->update_callback = update_killer_motion_and_facing_slot_c;
        actor->species = MONSTER_KILLER;
        register_node(node, project_sprite_chain);
        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        sprite->tile_y = tile_y;
        body = actor;
        sprite->frameTable = killer_slot_c_direction_frames;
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
                    sprite->frameTable = killer_slot_c_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, flags);
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = -1;
        body->action_callback.handler = update_the_entity_action_facing_direction_animation_dungeon_state;
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }
    return actor;
}
