#include "town/scene/collision.h"
#include "town/player/record.h"
#include "town/scene/active_object_overlap_g00529.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "records/Rec_D_80082D58.h"
#include "engine/script.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "dungeon/actor.h"
#include "town/event/state.h"
#include "dungeon/data.h"
#include "town/player/state.h"
#include "town/player.h"
#include "town/player/position_handlers.h"
#include "town/player/interaction_updates.h"
#include "town/player/input.h"
#include "town/event/motion.h"
#include "town.h"


typedef void (*DispatchFn)(void *, void *, void *, s32);



typedef struct S_7FFFE25C_4 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    void * unk_10;
    void * unk_14;
} S_7FFFE25C_4;   /* ((Rec_D_80082D58 *)arg0)->unk_58 in track_player_and_dispatch_handler */


extern CollisionBounds view_reference_bounds;

#include "town/data.h"

extern s32 check_object_type_and_data_tag(void *);
#include "town/map.h"

/* Adjusts the position and dispatches the current state handler for the owner. */
void track_player_and_dispatch_handler(Rec_D_80082D58 *context, MovingCollider *owner, ObjectPosition *adjusted_pos, s32 dispatch_param)
{
    TownPlayerRecord *state = &scene_object_payload_alias;
    CollisionBounds *offset = &view_reference_bounds;
    void *previous_owner = state->carried_object;
    void (*current)();
    s32 target_z;
    s32 dispatched;

    adjusted_pos->x.v = view_reference_entity.x.v;
    adjusted_pos->y.v = view_reference_entity.y.v;
    adjusted_pos->z.v = view_reference_entity.z.v + offset->offset_z;

    get_min_surface_probe_capped(adjusted_pos, (&position_query_scratch));
    apply_bound_adjustments(owner, adjusted_pos);
    resolve_collider_overlaps(owner, adjusted_pos);

    target_z = view_reference_entity.z.v + offset->offset_z;
    if (target_z - adjusted_pos->z.v >= 0x10) {
        adjusted_pos->z.v =
            target_z + owner->head.bounds->size_z;
    }

    current = scene_object_payload_alias.action_callback;
    dispatched = 1;

    {
        void *dispatch_context;
        void *dispatch_owner;
        void *dispatch_pos;
        void *handler;

        if (current == update_actor_interaction_actions || current == update_airborne_object_until_ground) {
            dispatch_context = context;
            dispatch_owner = owner;
            handler = ((S_7FFFE25C_4 *)(context->unk_58))->unk_08;
            dispatch_pos = adjusted_pos;
            ((DispatchFn)handler)(dispatch_context, dispatch_owner, dispatch_pos, dispatch_param);
        } else if (current == update_input_motion_and_action) {
            dispatch_context = context;
            dispatch_owner = owner;
            handler = ((S_7FFFE25C_4 *)(context->unk_58))->unk_14;
            dispatch_pos = adjusted_pos;
            ((DispatchFn)handler)(dispatch_context, dispatch_owner, dispatch_pos, dispatch_param);
        } else if (current == update_entity_and_dispatch_timed_state) {
            dispatch_context = context;
            dispatch_owner = owner;
            handler = ((S_7FFFE25C_4 *)(context->unk_58))->unk_0C;
            dispatch_pos = adjusted_pos;
            ((DispatchFn)handler)(dispatch_context, dispatch_owner, dispatch_pos, dispatch_param);
        } else if (current == dispatch_fallback_request) {
            unlink_and_remove_scene_object(context, owner, adjusted_pos, dispatch_param);
        } else if (!(current == update_actor_with_interaction_state || current == update_actor_movement_and_interaction ||
            current == update_actor_position_and_interaction || current == update_ground_countdown_unless_busy ||
            current == update_town_object_from_input || current == update_threshold_object_with_interaction ||
            current == update_actor_movement_with_radial_effects || current == dispatch_deferred_callback ||
            current == no_op_scene_callback_b || service_script_controller() != 0) || previous_owner != owner) {
            dispatch_context = context;
            dispatch_owner = owner;
            handler = ((S_7FFFE25C_4 *)(context->unk_58))->unk_10;
            dispatch_pos = adjusted_pos;
            ((DispatchFn)handler)(dispatch_context, dispatch_owner, dispatch_pos, dispatch_param);
        } else {
            dispatched = 0;
        }
    }
    if (dispatched != 0 && check_object_type_and_data_tag((u8 *)context + 0x4C) != 0) {
        retry_sound_sequence_when_ready();
    }
}
