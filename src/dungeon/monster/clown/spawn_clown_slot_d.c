#include "shared/entity.h"
#include "dungeon/monster/spawn_slots.h"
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
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/clown.h"
#include "dungeon/actor/state_ids.h"

/* Create a dungeon actor and initialize its placement, flags, and behavior. */
/* Creates Clown with default frames at clown_slot_d_direction_frames, applies spawn flags, and attempts valid tile placement. */
ActorRecord *spawn_clown_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 kind_or_bits;
    ActorRecord *actor_state = NULL;
    ActorRecord *actor;
    ObjectNodeHeader *object;
    SpriteFrameState *placement;
    ObjectPosition *attributes;
    s8 saved_tile_x;
    s8 saved_tile_y;
    s32 flags_14;
    s32 flags_1c;
    void *query_object;
    void *query_attributes;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        actor = NODE_BODY(object);
        actor_state = actor;
        object->update_callback = clown_object_callback_3;
        actor_state->species = MONSTER_CLOWN;
        register_node(object, project_sprite_chain);
        attributes = object->position;
        attributes->z.w.i = spawn_height;
        placement = object->sprite;
        kind_or_bits = spawn_flags & 3;
        placement->tile_y = saved_tile_y;
        placement->frameTable = clown_slot_d_direction_frames;
        placement->tile_x = saved_tile_x;
        if (kind_or_bits == 1) {
            flags_14 = actor_state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            flags_1c = actor_state->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            actor_state->flags14 = flags_14;
            actor_state->flags1C = flags_1c;
        } else if (kind_or_bits >= 2) {
            actor_state->flags14 |= ACTOR_CLASS_ENABLED;
            actor_state->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~3) == 0) {
                query_object = object;
                if (!(actor_state->flags14 & ACTOR_RESIST_SLEEP)) {
                    query_attributes = attributes;
                    kind_or_bits = generate_random_value();
                    if (kind_or_bits & 1) {
                        set_or_clear_actor_status_slot(actor_state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                        placement->frameTable = clown_slot_d_alt_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, attributes, placement, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_clown_actions;
        actor_state->flags1C |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        try_move_actor_to_valid_position(actor, attributes, placement, actor_state);
    }
    return actor_state;
}
