#include "shared/sprite_frame_state.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/naplass/allocate_actor_effect_object.h"
#include "shared/monster_ids.h"
#include "dungeon/monster/naplass.h"
#include "dungeon/monster/dragon.h"

/* Allocates an object, initializes its parts and actor state, and returns its work area. */
/* Creates Naplass with default frames at naplass_frame_set_1, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *allocate_actor_effect_object(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 primary_flags;
    s32 secondary_flags;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_monster_motion_and_facing;
        work->species = MONSTER_NAPLASS;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = kind_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = naplass_frame_set_1;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            primary_flags = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            secondary_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = primary_flags;
            work->flags1C = secondary_flags;
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((kind_flags & ~3) == 0 && !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                work->flags1C |= ACTOR_ASLEEP;
                set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                              (generate_random_value() & 0x3F) | 0x20);
                part_b->frameTable = naplass_frame_set;
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, kind_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_with_special;
        part_b->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
