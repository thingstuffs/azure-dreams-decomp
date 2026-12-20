/* Dispatches town actor scripts and updates actor surface motion, slot state, and output values. */
/* inferred-strong actor_script_motion_g00549; joins CL:town/func_8009DB64; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009DB64. */
#include "town/event/actor_script_motion_g00549.h"
#include "town/player/record.h"
#include "shared/entity_height_offsets.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/event.h"
#include "town/event/motion_callbacks_api.h"
#include "town/event/state.h"
#include "town/event/motion.h"
#include "town/player/state.h"
#include "town/player/position_handlers.h"
#include "town/player/interaction_updates.h"
#include "town/player.h"

/* Dispatches town object actions for the active script and owner state. */
s32 dispatch_active_town_object_script(TownObjectRecord *object, MovingCollider *owner, ObjectPosition *context, struct SpriteFrameState *extra_ptr) {
    TownVtable *vtable;
    MovingCollider *control;
    MovingCollider *control_page;
    MovingCollider *owner_control;
    void (*active_script)();

    control = &town_actor_control.collider;

    if (control->head.selected == &owner->head) {
        s32 index = control->selected_face;
        if (owner->pending_flags[selected_face_owner_flag_indices[index]] != 0) {
            if (control->pending_flags[index] == 1) {
                if (scene_object_payload_alias.action_callback == D_800924EC) {
                    vtable = object->state_handlers;
                    vtable->func0(object, owner, context, extra_ptr);
                    return 1;
                }
            }
            if (scene_object_payload_alias.action_callback == update_actor_with_interaction_state) {
                initialize_target_motion_state(object, owner, context, extra_ptr);
                return 1;
            }
            if (scene_object_payload_alias.action_callback == update_actor_movement_and_interaction) {
                if (D_800CFCCC == 0) {
                    initialize_target_motion(object, owner, context, extra_ptr);
                    return 1;
                }
            }
        }
        /* BYTES: Reusing the collider pointer changes the lookup after the branches join (bytes-20261220-624-50). */
        control_page = (MovingCollider *)0x800D0000;
    } else {
        /* BYTES: Reusing the collider pointer changes the lookup after the branches join (bytes-20261220-624-52). */
        control_page = (MovingCollider *)0x800D0000;
    }
    /* BYTES: Reusing the collider pointer changes the lookup after the branches join (bytes-20261220-624-55). */
    owner_control = (MovingCollider *)((u8 *)control_page - 0x34C);
    if (((owner_control->pending_flags[0] != 0) && (owner_control->slots[0] == &owner->head)) ||
        ((owner->pending_flags[1] != 0) &&
         (owner->slots[1] == &owner_control->head))) {
        active_script = scene_object_payload_alias.action_callback;
        if ((active_script == D_80091F64) ||
            (active_script == update_airborne_object_with_land_timer) ||
            (active_script == update_actor_and_dispatch_state)) {
            vtable = object->state_handlers;
            vtable->func18(object, owner, context, extra_ptr);
        }
    }
    return 0;
}

/* Update movement and height, transition the actor state, and copy its value to the context. */
void update_actor_surface_motion(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion, SpriteFrameState *context) {
    s16 surface_height;
    void *actor_callback;
    HeightBandValues *values;

    surface_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(subject, motion);
    resolve_collider_overlaps(subject, motion);
    if (subject->pending_flags[1] == 0) {
        if (surface_height - motion->z.w.i >= 4) {
            set_actor_drop_state(actor, subject, motion, context);
        } else {
            stop_at_max_z(subject, motion, surface_height);
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            actor->state_callback.as_pv = actor_output_update_address;
        }
    }
    dispatch_active_town_object_script(actor, subject, motion, context);
    actor_callback = actor->state_callback.as_pv;
    if (actor_callback != actor_surface_callback_address && actor_callback != actor_output_update_address && actor_callback != update_actor_with_controlled_motion) {
        values = actor->animation_tables.as_pv;
        if (values != 0)
            context->source = values->sources[0];
    }
}

/* Runs handlers when any slot flag is set and copies the stored value for eligible states. */
void update_actor_slots_and_output(TownObjectRecord *state_owner, MovingCollider *update_target, ObjectPosition *update_context, SpriteFrameState *output) {
    s32 slot;
    void *current_state;
    HeightBandValues *values;

    for (slot = 0; slot < 6; slot++) {
        if (town_actor_control.collider.pending_flags[slot] != 0 || town_actor_control.queued_flags[slot] != 0) {
            break;
        }
    }
    if (slot < 6) {
        if (update_target->pending_flags[1] == 0) {
            set_actor_motion_state(state_owner, &update_target->head, update_context, output);
        }
        resolve_collider_overlaps(update_target, update_context);
        dispatch_active_town_object_script(state_owner, update_target, update_context, output);
    }
    current_state = state_owner->state_callback.as_pm;
    if (current_state != actor_surface_callback_address && current_state != actor_output_update_address && current_state != update_actor_with_controlled_motion) {
        values = state_owner->animation_tables.as_pv;
        if (values != 0) {
            output->source = values->sources[0];
        }
    }
}
