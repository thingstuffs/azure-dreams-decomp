#include "shared/entity.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"

#include "dungeon/monster/ghosh.h"
#include "dungeon/actor/state_ids.h"




/* Allocate an actor, initialize its parts and mode flags, and return its work area. */
/* Creates the Ghosh boss node with frames at ghosh_direction_frames, applies spawn flags, and initializes its hidden
 * sprite. */
ActorRecord *allocate_boss_actor(s16 mode, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s16 mode_kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *actor;
    ActorRecord *actor_state;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        ghosh_boss_node = obj;
        obj->update_callback = update_boss_actor_movement;
        work->species = MONSTER_SELFI;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        mode_kind = mode & 3;
        part_b->frameTable = ghosh_direction_frames;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->tile_x = saved_tile_x;

        if (mode_kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (mode_kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, mode);
        actor_state = actor;
        actor_state->action_id = ACTOR_STATE_NONE;
        actor_state->route_room = -1;
        actor_state->action_callback.handler = update_boss_actor_action;
        actor_state->action_phase = 0;
        actor_state->tail.scratch.ghosh_boss.boss_active = 0;
        part_b->flags |= SPRITE_HIDDEN;
        try_move_actor_to_valid_position(actor_state, part_a, part_b, work);
    }
    return work;
}
