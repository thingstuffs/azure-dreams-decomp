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






#include "dungeon/monster/killer.h"
#include "dungeon/monster/killer_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"

/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Killer with default frames at killer_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_killer(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ActorRecord *result = 0;
    ObjectNodeHeader *created;
    ObjectPosition *position;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s16 saved_tile_x;
    s16 saved_tile_y;
    void *call_a0;
    void *call_a1;
    s32 kind;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    created = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (created != 0) {
        result = NODE_BODY(created);
        created->update_callback = update_monster_motion_and_facing;
        result->species = MONSTER_KILLER;
        register_node(created, project_sprite_chain);

        position = created->position;
        position->z.w.i = spawn_height;
        part_b = created->sprite;
        kind = flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = result;
        part_b->frameTable = killer_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            call_a0 = created;
            if ((flags & ~3) == 0) {
                if (!(result->flags14 & ACTOR_RESIST_SLEEP)) {
                    call_a1 = position;
                    if (generate_random_value() & 1) {
                        result->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(result, STATUS_SLEEP,
                            (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = killer_frame_set_2;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(created, position, part_b,
            flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_killer_behavior;
        try_move_actor_to_valid_position(actor, position,
            part_b, result);
    }

    return result;
}
