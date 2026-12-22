#include "shared/entity.h"
#include "shared/monster_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/nyuel/spawn_nyuel_slot_d.h"
#include "shared/object_node.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"

/* Creates a Nyuel actor at the supplied tile and height, then initializes mode flags, status, and
 * callbacks. */
void *spawn_nyuel(s16 spawn_flags, s16 tile_x, s32 tile_y, s32 spawn_height) {
    s32 held_b;
    ActorRecord *body;
    ObjectNodeHeader *object;
    ObjectPosition *child_a;
    SpriteFrameState *child_b;
    ActorRecord *body_alias;

    held_b = tile_y;
    body = 0;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        body = NODE_BODY(object);
        body->species = MONSTER_NYUEL;
        register_node(object, project_sprite_chain);

        child_a = object->position;
        tile_y = spawn_flags & 3;
        child_a->z.w.i = spawn_height;
        child_b = object->sprite;
        child_b->tile_x = tile_x;
        child_b->tile_y = held_b;
        body_alias = body;

        if (tile_y == 1) {
            body->action_callback.address = nyuel_slot_d_action_callback;
            body->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            body->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            child_b->frameTable = nyuel_frame_set_7;
        } else if (tile_y >= 2) {
            body->action_callback.address = nyuel_slot_d_action_callback;
            body->flags14 |= ACTOR_CLASS_ENABLED;
            body->flags1C |= ACTOR_PLAYER_SIDE;
            child_b->frameTable = nyuel_frame_set_7;
        } else {
            if ((s16)(spawn_flags & ~3) == 0) {
                if (!(body->flags14 & ACTOR_RESIST_SLEEP) && (generate_random_value() & 1)) {
                    set_or_clear_actor_status_slot(body, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    child_b->frameTable = nyuel_slot_d_sleep_direction_frames;
                }
                body_alias->action_callback.address = nyuel_slot_d_action_callback;
                child_b->frameTable = nyuel_frame_set_7;
            } else {
                body->action_callback.address = nyuel_slot_d_action_callback;
                child_b->frameTable = nyuel_frame_set_7;
            }
        }
        object->update_callback = D_8015EA98;
        initialize_actor_sprite_and_animation(object, child_a, child_b, (s16)spawn_flags);
        body_alias->action_id = ACTOR_STATE_NONE;
        body_alias->route_room = -1;
        try_move_actor_to_valid_position(body_alias, child_a, child_b, body);
    }
    return body;
}
