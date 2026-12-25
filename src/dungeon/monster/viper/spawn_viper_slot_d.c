#include "dungeon/monster/viper_frames.h"
#include "dungeon/monster/spawn_slots.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"

#include "dungeon/monster/viper.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"
#include "dungeon/monster/blume.h"

/* Allocate an actor and initialize its parts and behavior from the spawn flags. */
/* Creates Viper with default frames at D_80162A7C, applies spawn flags, and attempts valid tile placement. */
ActorRecord *spawn_viper_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *work = 0;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 kind;
    s32 random_bits;
    s8 saved_tile_x;
    s8 saved_tile_y;
    void *obj_arg;
    void *part_arg;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_monster_motion_and_facing;
        work->species = MONSTER_VIPER;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = viper_slot_d_idle_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            obj_arg = obj;
            if ((spawn_flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    part_arg = part_a;
                    random_bits = generate_random_value();
                    obj_arg = obj;
                    if (random_bits & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = viper_frame_set_8;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_with_special;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
