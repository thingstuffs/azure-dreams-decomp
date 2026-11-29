#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* cfail-repair: tf7-phase1-cache-v3 */
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/killer.h"

typedef struct R03_80170A28_S_80170A28_2 R03_80170A28_S_80170A28_2;
typedef struct ActionState ActionState;
typedef struct ActorSprite ActorSprite;



void update_killer_motion_and_facing_slot_c(void *entity, R03_80170A28_S_80170A28_2 *motion, void *part);
void update_the_entity_action_facing_direction_animation_dungeon_state(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
extern M2C_UNK killer_slot_c_direction_frames;
extern M2C_UNK killer_slot_c_sleep_direction_frames;

/* Allocates and initializes a dungeon object with flags and placement parameters. */
/* Creates Killer with default frames at killer_slot_c_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *spawn_killer_slot_c(s16 init_flags, s32 pos_x, s32 pos_y, s16 init_value) {
    ActorRecord *object_state;
    void *body;
    ObjectNodeHeader *object;
    u16 saved_value;
    ObjectPosition *base_data;
    s8 saved_y;
    s8 saved_x;
    s32 mode_or_flags;
    s32 config_value;
    SpriteFrameState *placement;
    ActorRecord *extended_state;

    saved_x = pos_x;
    saved_value = init_value;
    saved_y = pos_y;
    pos_y = 0;
    object_state = (void *)pos_y;
    pos_x = 0x112;
    object = allocate_list_node(pos_x, &scene_object_list_anchor.next);
    if (object != NULL) {
        body = object + 1;
        object_state = body;
        object->update_callback = &update_killer_motion_and_facing_slot_c;
        object_state->species = MONSTER_KILLER;
        register_node(object, project_sprite_chain);
        config_value = (s32) &killer_slot_c_direction_frames;
        base_data = object->position;
        base_data->z.w.i = saved_value;
        placement = object->sprite;
        mode_or_flags = init_flags & 3;
        placement->tile_y = saved_y;
        extended_state = body;
        placement->frameTable = (void *) config_value;
        placement->tile_x = saved_x;
        if (mode_or_flags == 1) {
            object_state->flags14 = (s32) (object_state->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER));
            object_state->flags1C = (object_state->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER));
        } else if (mode_or_flags >= 2) {
            object_state->flags14 = (s32) (object_state->flags14 | ACTOR_CLASS_ENABLED);
            object_state->flags1C = (object_state->flags1C | ACTOR_PLAYER_SIDE);
        } else {
            config_value = init_flags & ~3;
            if ((config_value << 0x10) == 0) {
                if (!(object_state->flags14 & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        object_state->flags1C = (object_state->flags1C | ACTOR_ASLEEP);
                        set_or_clear_actor_status_slot(object_state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                        placement->frameTable = &killer_slot_c_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(object, base_data, placement, (s16)(s32) init_flags);
        extended_state->action_id = 0xFF;
        extended_state->route_room = -1;
        extended_state->unk_8C.address = &update_the_entity_action_facing_direction_animation_dungeon_state;
        try_move_actor_to_valid_position(extended_state, base_data, placement, object_state);
    }
    return object_state;
}
