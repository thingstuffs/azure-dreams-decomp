#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/monster/battnel.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"

/* Creates Battnel with default frames at battnel_slot_f_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_battnel(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_monster_motion_and_facing;
        work->creature.species = MONSTER_BATTNEL;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = battnel_slot_f_direction_frames;
        part_b->tile_x = saved_tile_x;
        if (kind == MONSTER_SPAWN_FAMILIAR) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0 && !(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
            if (generate_random_value() & 1) {
                work->creature.state_flags |= ACTOR_ASLEEP;
                set_or_clear_actor_status_slot(work, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                part_b->frameTable = battnel_slot_f_sleep_direction_frames;
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_battnel_turn_action;
        actor->action_data.halves.low = -1;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
