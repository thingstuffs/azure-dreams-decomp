#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/dragon/create_mode_configured_actor.h"
#include "shared/monster_ids.h"

/* Creates a Dragon actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_dragon_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 part_id)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 flags;
    s32 extra_flags;
    s8 saved_x;
    s16 saved_id;
    s8 saved_y;

    work = 0;
    saved_x = tile_x;
    saved_id = part_id;
    saved_y = tile_y;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = D_8016AA28;
        work->species = MONSTER_DRAGON;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = saved_id;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_y;
        actor = work;
        part_b->frameTable = dragon_slot_f_direction_frames;
        part_b->tile_x = saved_x;

        if (kind == 1) {
            flags = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            extra_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = flags;
            work->flags1C = extra_flags;
        } else if (kind >= 2) {
            flags = work->flags14 | ACTOR_CLASS_ENABLED;
            extra_flags = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = flags;
            work->flags1C = extra_flags;
        } else if (((spawn_flags & ~3) << 16) == 0) {
            if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = dragon_slot_f_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);
        actor->action_id = 0xFF;
        actor->route_room = -1;
        actor->unk_8C.address = &dragon_slot_f_action_callback;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
