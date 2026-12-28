#include "dungeon/monster/baloon_frames.h"
#include "shared/entity.h"
#include "dungeon/monster/baloon.h"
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
#include "dungeon/actor/state_ids.h"







/*
 * Spawns a hovering Baloon at the tile, on the side the two low bits of flags choose; with flags 0 it may start
 * asleep. Returns it, or 0 if no node is free.
 */
ActorRecord *spawn_baloon(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_baloon_motion_and_facing;
        work->creature.species = MONSTER_BALOON;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = baloon_default_frames;
        part_b->tile_x = saved_tile_x;
        work->action_count = 0;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            left = work->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            right = work->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            left = work->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            right = work->creature.state_flags | ACTOR_PLAYER_SIDE;
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else {
            if ((flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      NEW_MONSTER_SLEEP_TIME());
                        part_b->frameTable = baloon_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_baloon_turn_action;
        work->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
