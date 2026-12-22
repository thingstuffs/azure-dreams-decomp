
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "dungeon/monster/tyrant/spawn.h"
#include "dungeon/monster/tyrant_frames.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

typedef struct T_80170AA4_S_80170AA4_2 T_80170AA4_S_80170AA4_2;
typedef struct ActorSpriteView ActorSpriteView;


/* Allocate a dungeon object and initialize its placement, flags, and behavior. */
/* Creates Tyrant with default frames at tyrant_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
 void *update_variant_part_brightness(s16 spawn_flags, s16 x, s16 y, s16 config_value) {
    ActorRecord *object_state;
    ActorRecord *body;
    s32 mode_or_roll;
    u16 state_flags;
    SpriteFrameState *placement;
    ObjectPosition *config;
    ActorRecord *behavior;
    ObjectNodeHeader *object;
    s8 saved_x;
    s16 saved_config_value;
    s8 saved_y;
    void *init_config;

    object_state = NULL;
    saved_x = x;
    saved_config_value = config_value;
    saved_y = y;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != NULL) {
        body = NODE_BODY(object);
        object_state = body;
        object->update_callback = &func_80158AA4;
        object_state->species = MONSTER_TYRANT;
        register_node(object, project_sprite_chain);
        config = object->position;
        config->z.w.i = saved_config_value;
        placement = object->sprite;
        mode_or_roll = spawn_flags & 3;
        placement->tile_y = saved_y;
        behavior = body;
        placement->frameTable = tyrant_slot_c_direction_frames;
        placement->tile_x = saved_x;
        if (mode_or_roll == 1) {
            state_flags = object_state->action_state_flags;
            object_state->flags14 = (s32) (object_state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER));
            object_state->action_state_flags = (u16) (state_flags | 0x4000);
            object_state->flags1C = (object_state->flags1C | 0x6000);
        } else if (mode_or_roll >= 2) {
            state_flags = object_state->action_state_flags;
            object_state->flags14 = (s32) (object_state->flags14 | ACTOR_CLASS_ENABLED);
            object_state->action_state_flags = (u16) (state_flags | 0x4000);
            object_state->flags1C = (object_state->flags1C | ACTOR_PLAYER_SIDE);
        } else if (((spawn_flags & ~3) << 0x10) == 0) {
            if (!(object_state->flags14 & ACTOR_RESIST_SLEEP)) {
                init_config = config;
                mode_or_roll = generate_random_value();
                if (mode_or_roll & 1) {
                    object_state->flags1C = (object_state->flags1C | ACTOR_ASLEEP);
                    set_or_clear_actor_status_slot(object_state, 1, (generate_random_value() & 0x3F) | 0x20);
                    placement->frameTable = tyrant_slot_c_sleep_direction_frames;
                }
            }
        }
        initialize_actor_sprite_and_animation(object, config, placement, spawn_flags);
        behavior->action_id = 0xFF;
        behavior->route_room = -1;
        behavior->unk_8C.handler = &update_a_dungeon_actor_s_behavior_facing_animation_state;
        placement->flags = (u16) (placement->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        behavior->tail.scratch.tyrant.element = (s16) ((u16) object_state->flags14 & ACTOR_ELEMENT_MASK);
        try_move_actor_to_valid_position(behavior, config, placement, object_state);
    }
    return object_state;
}
