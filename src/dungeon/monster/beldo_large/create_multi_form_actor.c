#include "shared/entity.h"
#include "dungeon/monster/beldo_large_data.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"

extern void beldo_large_action_resume_address(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
extern s32 clear_center_tile_flags_when_enabled(void);

extern M2C_UNK beldo_initial_direction_frames;


/* Creates Beldo's multi-form actor when the center-tile check allows it, then initializes its hidden
 * sprite and state. */
u8 *create_multi_form_actor(s16 init_flags, s32 value24, s32 value25, s32 value0A) {
    u8 *result;
    s32 mode;
    ObjectNodeHeader *obj;
    ActorRecord *child;
    ObjectPosition *first;
    SpriteFrameState *second;
    s16 saved_init_flags;
    s16 saved_value24;
    s16 saved_value25;
    s16 saved_value0A;

    result = NULL;
    saved_value0A = value0A;
    saved_init_flags = init_flags;
    saved_value24 = value24;
    saved_value25 = value25;
    if (clear_center_tile_flags_when_enabled() == 0) {
        obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
        if (obj != NULL) {
            result = NODE_BODY(obj);
            beldo_actor_nodes = obj;
            obj->update_callback = &update_actor_callbacks_and_motion;
            child = NODE_BODY(obj);
            child->species = 0x38;
            register_node(obj, project_sprite_chain);
            first = obj->position;
            first->z.w.i = saved_value0A;
            second = obj->sprite;
            mode = saved_init_flags & 3;
            second->tile_x = saved_value24;
            second->frameTable = &beldo_initial_direction_frames;
            second->tile_y = saved_value25;
            if (mode == 1) {
                child->flags14 = child->flags14 | 0x6000;
                child->flags1C = child->flags1C | 0x6000;
            } else if (mode >= 2) {
                child->flags14 = child->flags14 | 0x2000;
                child->flags1C = child->flags1C | 0x2000;
            }
            child->unk_AC.parts.mode = 0;
            second->flags = second->flags | 0x400;
            initialize_actor_sprite_and_animation(obj, first, second, saved_init_flags);
            child->action_id = 0xFF;
            child->route_room = -1;
            child->unk_8C.address = beldo_large_action_resume_address;
            *(s8 *)&child->unk_AA = 0;
            second->flags = second->flags | 0x80;
            try_move_actor_to_valid_position(child, first, second, (ActorRecord *)result);
        }
    }
    return result;
}
