#include "shared/position_query.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "records/Rec_D_80082D58.h"
#include "engine/script.h"
#include "shared/position_views.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/event.h"
#include "town/event/object.h"
#include "town/map.h"
#include "town/data.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/position_handlers.h"
#include "town/player/state.h"
#include "town/event/state.h"
#include "town/player/input.h"
#include "town/event/motion.h"
#include "town/player/interaction_updates.h"
#include "town/scene/active_object_overlap_g00529.h"

extern CollisionBounds view_reference_bounds;


typedef void (*DispatchFn)(void *, void *, void *, s32);



typedef struct S_8009B9BC_4 {
    u8 pad_00[0x8];
    s32 unk_08;
    s32 unk_0C;
    void * unk_10;
    s32 unk_14;
} S_8009B9BC_4;   /* the object's state_handlers table in resolve_owner_position_and_dispatch */
















/* Resolve the owner position and dispatch its handler for the current town state. */
void resolve_owner_position_and_dispatch(TownObjectRecord *object, MovingCollider *owner, ObjectPosition *resolved_pos, s32 dispatch_param)
{
    TownPlayerRecord *state = &scene_object_payload_alias;
    void *previous_owner = state->carried_object;
    void (*current_state)();
    s32 target_z;
    s32 dispatched;

    resolved_pos->x.v = view_reference_entity.x.v;
    resolved_pos->y.v = view_reference_entity.y.v;
    resolved_pos->z.v = view_reference_entity.z.v + view_reference_bounds.offset_z;

    get_min_surface_probe_capped(resolved_pos, &position_query_scratch);
    apply_bound_adjustments(owner, resolved_pos);
    resolve_collider_overlaps(owner, resolved_pos);

    target_z = view_reference_entity.z.v + view_reference_bounds.offset_z;
    if (target_z - resolved_pos->z.v >= 0x10) {
        resolved_pos->z.v =
            target_z + owner->head.bounds->size_z;
    }

    current_state = scene_object_payload_alias.action_callback;
    dispatched = 1;

    if (current_state == update_actor_interaction_actions || current_state == update_airborne_object_until_ground) {
        ((DispatchFn)((S_8009B9BC_4 *)(object->state_handlers))->unk_08)(object, owner, resolved_pos,
            dispatch_param);
    } else if (current_state == update_input_motion_and_action) {
        ((DispatchFn)((S_8009B9BC_4 *)(object->state_handlers))->unk_14)(object, owner, resolved_pos,
            dispatch_param);
    } else if (current_state == update_entity_and_dispatch_timed_state) {
                /* MATCH: preserve the fourth argument register allocation. */
        ((DispatchFn)((S_8009B9BC_4 *)(object->state_handlers))->unk_0C)(object, owner, resolved_pos,
            dispatch_param);
    } else if (current_state == dispatch_fallback_request) {
        unlink_and_remove_scene_object(object, owner, resolved_pos, dispatch_param);
    } else {
        if (!(current_state == update_actor_with_interaction_state || current_state == update_actor_movement_and_interaction ||
              current_state == update_actor_position_and_interaction || current_state == update_ground_countdown_unless_busy ||
              current_state == update_town_object_from_input || current_state == update_threshold_object_with_interaction ||
              current_state == update_actor_movement_with_radial_effects || current_state == dispatch_deferred_callback ||
              current_state == no_op_scene_callback_b || service_script_controller() != 0) ||
            previous_owner != owner) {
            ((DispatchFn)((S_8009B9BC_4 *)(object->state_handlers))->unk_10)(object, owner, resolved_pos,
                dispatch_param);
        } else {
            dispatched = 0;
        }
    }
    if (dispatched != 0 && check_object_type_and_data_tag((u8 *)object + 0x4C) != 0) {
        retry_sound_sequence_when_ready();
    }
}
