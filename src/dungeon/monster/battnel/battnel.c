#include "shared/entity.h"
#include "dungeon/monster/spawn_slots.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/monster/battnel.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"

/* Allocates a dungeon object and initializes its flags, parts, and actor state. */
/* Creates Battnel with default frames at battnel_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *create_battnel_actor(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work = 0;
    void *body;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 flags_or_roll;
    s32 secondary_flags;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *part_arg;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        body = obj + 1;
        work = body;
        obj->update_callback = update_dragon_motion_and_facing;
        work->species = MONSTER_BATTNEL;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = body;
        part_b->frameTable = battnel_slot_c_direction_frames;
        part_b->tile_x = saved_tile_x;
        do {

            if (kind == 1) {
                flags_or_roll = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
                secondary_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
                work->flags14 = flags_or_roll;
                work->flags1C = secondary_flags;
            } else if (kind >= 2) {
                flags_or_roll = work->flags14 | ACTOR_CLASS_ENABLED;
                secondary_flags = work->flags1C | ACTOR_PLAYER_SIDE;
                work->flags14 = flags_or_roll;
                work->flags1C = secondary_flags;
            } else {
                part_arg = obj;
                if ((spawn_flags & ~3) == 0) {
                    if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                        part_arg = part_a;
                        flags_or_roll = generate_random_value();
                        part_arg = obj;
                        if (!(flags_or_roll & 1)) {
                            break;
                        }
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = battnel_slot_c_sleep_direction_frames;
                    }
                }
            }
            part_arg = obj;

        } while (0);
        initialize_actor_sprite_and_animation(part_arg, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_battnel_turn_action;
        actor->action_data.halves.low = -1;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
