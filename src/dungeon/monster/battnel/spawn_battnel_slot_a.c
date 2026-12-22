#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/battnel/spawn_battnel_slot_a.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"

/* Creates a Battnel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_battnel_slot_a(s16 flags, s16 value_24, s16 value_25, s16 value_0A)
{
    s32 kind;
    ActorRecord *work;
    ActorRecord *actor;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    s32 left;
    s32 right;
    s8 tile_x;
    s8 tile_y;

    work = 0;
    tile_x = value_24;
    tile_y = value_25;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        actor = NODE_BODY(obj);
        work = actor;
        obj->update_callback = D_8014CA30;
        work->species = MONSTER_BATTNEL;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = value_0A;
        part_b = obj->sprite;
        kind = flags & 3;
        part_b->tile_y = tile_y;
        part_b->frameTable = battnel_slot_a_direction_frames;
        part_b->tile_x = tile_x;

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
            if ((s16)(flags & ~3) == 0 && !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                left = generate_random_value();
                if (left & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = battnel_slot_a_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = D_8014CE5C;
        actor->action_data.halves.low = -1;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
