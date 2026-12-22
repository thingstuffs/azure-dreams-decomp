#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/nyuel/spawn_factory_slot_c.h"
#include "shared/object_node.h"
#include "modules/dungeon_ovl_bcf094.h"
#include "shared/monster_ids.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"

/* Creates a Nyuel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_nyuel(s16 spawn_flags, s16 tile_x, s32 tile_y, s32 spawn_height)
{
    ActorRecord *result;
    ObjectNodeHeader *created;
    ObjectPosition *position;
    SpriteFrameState *part_ptr;
    ActorRecord *actor_ptr;
    s32 saved_tile_y;

    saved_tile_y = tile_y;
    result = 0;
    created = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (created != 0) {
        result = NODE_BODY(created);
        result->species = MONSTER_NYUEL;
        register_node(created, project_sprite_chain);

        position = created->position;
        tile_y = spawn_flags & 3;
        position->z.w.i = spawn_height;
        part_ptr = created->sprite;
        (part_ptr)->tile_x = tile_x;
        (part_ptr)->tile_y = saved_tile_y;
        actor_ptr = result;

        if (tile_y == 1) {
            result->action_callback.address = nyuel_slot_c_action_callback;
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            (part_ptr)->frameTable = nyuel_frame_set_6;
        } else if (tile_y >= 2) {
            result->action_callback.address = nyuel_slot_c_action_callback;
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
            (part_ptr)->frameTable = nyuel_frame_set_6;
        } else {
            if ((s16)(spawn_flags & ~3) == 0) {
                if (!(result->flags14 & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
                    set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    (part_ptr)->frameTable = nyuel_slot_c_sleep_direction_frames;
                }
                actor_ptr->action_callback.address = nyuel_slot_c_action_callback;
            (part_ptr)->frameTable = nyuel_frame_set_6;
            } else {
                result->action_callback.address = nyuel_slot_c_action_callback;
            (part_ptr)->frameTable = nyuel_frame_set_6;
            }
        }
        created->update_callback = func_80158A98;
        initialize_actor_sprite_and_animation(created, position, part_ptr, (s16)spawn_flags);
        actor_ptr->action_id = ACTOR_STATE_NONE;
        actor_ptr->route_room = -1;
        try_move_actor_to_valid_position(actor_ptr, position, part_ptr, result);
    }
    return result;
}
