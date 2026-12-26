#include "shared/actor_property_flags.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/nyuel/spawn_factory_default.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/nyuel_frames.h"

/* Creates a Nyuel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
ActorRecord *spawn_nyuel_slot_g(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    u8 saved_tile_x = tile_x;
    u8 saved_tile_y = tile_y;
    ActorRecord *result;
    ObjectNodeHeader *allocation;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *secondary;

    result = 0;
    allocation = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (allocation != 0) {
        result = NODE_BODY(allocation);
        result->species = MONSTER_NYUEL;
        register_node(allocation, project_sprite_chain);

        part_a = allocation->position;
        part_a->z.w.i = spawn_height;
        part_b = allocation->sprite;
        part_b->tile_x = saved_tile_x;
        part_b->tile_y = saved_tile_y;
        secondary = result;

        if ((flags & 3) == 1) {
            result->action_callback.handler = update_nyuel_behavior;
            result->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
            result->flags1C |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
            part_b->frameTable = nyuel_direction_frames;
        } else {
            if ((flags & 3) >= 2) {
                result->action_callback.handler = update_nyuel_behavior;
                result->flags14 |= ACTOR_CLASS_ENABLED;
                result->flags1C |= ACTOR_PLAYER_SIDE;
                part_b->frameTable = nyuel_direction_frames;
            } else {
                if ((flags & -4) == 0) {
                    if ((result->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                        if ((generate_random_value() & 1) != 0) {
                            set_or_clear_actor_status_slot(result, STATUS_SLEEP,
                                          (generate_random_value() & 0x3F) | 0x20);
                            part_b->frameTable = nyuel_frame_set_1;
                        }
                    }
                    secondary->action_callback.handler = update_nyuel_behavior;
                    part_b->frameTable = nyuel_direction_frames;
                } else {
                    result->action_callback.handler = update_nyuel_behavior;
                    part_b->frameTable = nyuel_direction_frames;
                }
            }
        }
        allocation->update_callback = update_monster_facing_and_contact;
        initialize_actor_sprite_and_animation(allocation, part_a, part_b, flags);

        secondary->action_id = ACTOR_STATE_NONE;
        secondary->route_room = -1;
        try_move_actor_to_valid_position(secondary, part_a, part_b, result);
    }
    return result;
}
