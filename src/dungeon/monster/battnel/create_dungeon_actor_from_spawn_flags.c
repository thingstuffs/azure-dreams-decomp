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

/* Creates a dungeon actor and initializes its parts and state from the spawn flags. */
/* Creates Battnel with default frames at battnel_slot_f_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *create_dungeon_actor_from_spawn_flags(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    void *body;
    ActorRecord *actor;
    s32 state_bits;
    s32 next_state_bits;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *saved_part;

    work = 0;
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
        part_b->frameTable = battnel_slot_f_direction_frames;
        part_b->tile_x = saved_tile_x;
        do {

            if (kind == 1) {
                state_bits = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
                next_state_bits = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
                work->flags14 = state_bits;
                work->flags1C = next_state_bits;
            } else if (kind >= 2) {
                state_bits = work->flags14 | ACTOR_CLASS_ENABLED;
                next_state_bits = work->flags1C | ACTOR_PLAYER_SIDE;
                work->flags14 = state_bits;
                work->flags1C = next_state_bits;
            } else {
                saved_part = obj;
                if ((spawn_flags & ~3) == 0) {
                    if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                        saved_part = part_a;
                        state_bits = generate_random_value();
                        saved_part = obj;
                        if (!(state_bits & 1)) {
                            break;
                        }
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = battnel_slot_f_sleep_direction_frames;
                    }
                }
            }
            saved_part = obj;

        } while (0);
        initialize_actor_sprite_and_animation(saved_part, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_battnel_turn_action;
        actor->action_data.halves.low = -1;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
