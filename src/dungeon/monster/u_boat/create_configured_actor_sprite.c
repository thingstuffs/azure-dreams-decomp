#include "dungeon/monster/u_boat_frames.h"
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







#include "dungeon/monster/u_boat.h"
#include "dungeon/actor/state_ids.h"

/* Creates a U-Boat actor, initializes its status and tile placement, and creates a linked directional
 * display. */
ActorRecord *create_configured_actor_sprite(s16 mode, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s8 saved_tile_x = tile_x;
    s8 saved_tile_y = tile_y;
    s32 kind;
    u16 saved_x;
    u16 saved_y;
    ObjectNodeHeader *object;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *work_copy;

    work = 0;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        work = NODE_BODY(object);
        object->update_callback = update_actor_visual_motion;
        work->species = MONSTER_U_BOAT;
        register_node(object, project_sprite_chain);

        part_a = object->position;
        kind = mode & 3;
        part_a->z.w.i = spawn_height;
        part_b = object->sprite;
        work_copy = work;
        part_b->frameTable = uboat_default_frames;
        part_b->tile_x = saved_tile_x;
        part_b->tile_y = saved_tile_y;

        if (kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((mode & -4) == 0) {
            if ((work->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                if (generate_random_value() & 1) {
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = uboat_action_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(object, part_a, part_b, mode);
        work_copy->action_id = ACTOR_STATE_NONE;
        work_copy->route_room = -1;
        work_copy->action_callback.handler = update_actor_turn_and_action;
        work->flags1C |= ACTOR_HOVERING;
        work_copy->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(work_copy, part_a, part_b, work);

        work_copy->tail.scratch.u_boat.submerged = 0;
        saved_x = part_b->scale_x;
        saved_y = part_b->scale_y;
        part_b->scale_x = 0;
        part_b->scale_y = 0;
        create_owner_linked_directional_object(work_copy, part_a, part_b);
        part_b->scale_x = saved_x;
        part_b->scale_y = saved_y;
    }

    return work;
}
