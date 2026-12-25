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
#include "dungeon/actor/status.h"
#include "engine/node.h"





#include "dungeon/monster/ifrit.h"
#include "dungeon/monster/ifrit_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"

/* Creates a Ifrit actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_ifrit_slot_g(s16 mask, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *object;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 value_14;
    s32 value_1C;
    s8 saved_tile_x;
    s16 saved_height;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_height = spawn_height;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        work = NODE_BODY(object);
        object->update_callback = update_monster_motion_and_facing;
        work->species = MONSTER_IFRIT;
        register_node(object, project_sprite_chain);

        part_a = object->position;
        part_a->z.w.i = saved_height;
        part_b = object->sprite;
        kind = mask & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = ifrit_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            value_14 = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            value_1C = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = value_14;
            work->flags1C = value_1C;
        } else if (kind >= 2) {
            value_14 = work->flags14 | ACTOR_CLASS_ENABLED;
            value_1C = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = value_14;
            work->flags1C = value_1C;
        } else if ((mask & ~3) == 0) {
            if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                value_14 = generate_random_value();
                if (value_14 & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = ifrit_frame_set;
                }
            }
        }
        initialize_actor_sprite_and_animation(((object)), part_a, part_b, mask);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_without_special;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
