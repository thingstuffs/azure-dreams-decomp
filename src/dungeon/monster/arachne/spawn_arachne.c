#include "dungeon/monster/arachne.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/monster_ids.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/state.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"

/* Update callback, action continuation and frame tables (default, then the
 * sleeping set).  They are the shared dragon/arachne code and data at this bank's
 * own addresses; the canonical names sit at 0x80170800-based addresses and the
 * home bank does not rebind them, so the address names stay. */

/* Allocate Arachne, set its spawn state and frames, and try a valid tile. */
ActorRecord *spawn_arachne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *work;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *body;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        body = obj + 1;
        work = body;
        obj->update_callback = update_monster_motion_and_facing;
        work->species = MONSTER_ARACHNE;
        register_node(obj, project_sprite_chain);
        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        kind = spawn_flags & 3;
        sprite->tile_y = saved_tile_y;
        actor = work;
        sprite->frameTable = arachne_slot_e_direction_frames;
        sprite->tile_x = saved_tile_x;
        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            left = work->flags14 | ACTOR_CLASS_ENABLED;
            right = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = left;
            work->flags1C = right;
        } else {
            if ((spawn_flags & ~3) == 0 && !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                left = generate_random_value();
                if (left & 1) {
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    sprite->frameTable = arachne_slot_e_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        try_move_actor_to_valid_position(actor, position, sprite, work);
    }
    return work;
}
