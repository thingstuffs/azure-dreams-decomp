#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/nyuel/spawn_factory_slot_a.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "modules/dungeon_ovl_bdb094.h"

/* Creates a Nyuel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_nyuel(s16 spawn_flags, s16 tile_x, s32 tile_y, s32 spawn_height)
{
    ActorRecord *result = 0;
    unsigned long slot1;
    s16 saved_tile_y;
    ActorRecord *resultAlias;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    s16 saved_spawn_flags;
    SpriteFrameState *partB;
    s32 mode;
    s32 randomTest;
    slot1 = (unsigned long)spawn_height;
    saved_tile_y = tile_y;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    saved_spawn_flags = spawn_flags;
    if (obj != 0) {
        result = NODE_BODY(obj);
        result->species = MONSTER_NYUEL;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = (s32)slot1;
        partB = obj->sprite;
        partB->tile_x = tile_x;
        partB->tile_y = saved_tile_y;
        resultAlias = result;

        mode = spawn_flags & 3;
        if (mode == 1) {
            result->action_callback.address = nyuel_slot_a_action_callback;
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            partB->frameTable = nyuel_frame_set_5;
        } else if (mode >= 2) {
            result->action_callback.address = nyuel_slot_a_action_callback;
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
            partB->frameTable = nyuel_frame_set_5;
        } else {
            spawn_flags = (s16)(spawn_flags & -4);
            if (spawn_flags == 0) {
                if ((result->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                    randomTest = generate_random_value() & 1;
                    if (randomTest != 0) {
                        s32 random = generate_random_value();

                        set_or_clear_actor_status_slot(result, STATUS_SLEEP, (random & 0x3F) | 0x20);
                        partB->frameTable = nyuel_slot_a_sleep_direction_frames;
                    }
                } else {
                }
                resultAlias->action_callback.address = nyuel_slot_a_action_callback;
                partB->frameTable = nyuel_frame_set_5;
            } else {
                result->action_callback.address = nyuel_slot_a_action_callback;
                partB->frameTable = nyuel_frame_set_5;
            }
        }

        obj->update_callback = D_8014CA98;
        initialize_actor_sprite_and_animation(obj, position, partB, saved_spawn_flags);

        resultAlias->action_id = ACTOR_STATE_NONE;
        resultAlias->route_room = -1;
        try_move_actor_to_valid_position(resultAlias, position, partB, result);
    }
    return result;
}
