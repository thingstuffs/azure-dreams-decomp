/* Dispatches town actor scripts and updates actor surface motion, slot state, and output values. */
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
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "town/player/interaction_updates.h"
#include "town/player.h"
#include "town/player/input.h"

/* Runs a town object's reaction to the player: a face contact with a matching action returns 1; meeting an airborne
 * player runs MOVABLE_AIRBORNE. */
s32 dispatch_town_object_contact_actions(TownObjectRecord *object, MovingCollider *owner, ObjectPosition *position, struct SpriteFrameState *sprite) {
    TownStateHandler *handlers;
    MovingCollider *control;
    void (*active_script)();

    control = &town_actor_control.collider;

    if (control->head.selected == &owner->head) {
        s32 index = control->selected_face;
        if (owner->contact_counts[selected_face_owner_flag_indices[index]] != 0) {
            if (control->contact_counts[index] == 1) {
                if (town_player_record.action_callback == update_actor_input_actions) {
                    handlers = object->state_handlers;
                    handlers[MOVABLE_TOUCHED](object, owner, position, sprite);
                    return 1;
                }
            }
            if (town_player_record.action_callback == update_actor_with_interaction_state) {
                initialize_target_motion_state(object, owner, position, sprite);
                return 1;
            }
            if (town_player_record.action_callback == update_actor_movement_and_interaction) {
                if (town_actor_control.collider.selected_face == 0) {
                    initialize_target_motion(object, owner, position, sprite);
                    return 1;
                }
            }
        }
    }
    if (((town_actor_control.collider.contact_counts[0] != 0) && (town_actor_control.collider.slots[0] == &owner->head)) ||
        ((owner->contact_counts[1] != 0) &&
         (owner->slots[1] == &town_actor_control.collider.head))) {
        active_script = town_player_record.action_callback;
        if ((active_script == update_movement_and_expire_state) ||
            (active_script == update_player_fall_until_landing) ||
            (active_script == steer_player_jump_to_apex)) {
            handlers = object->state_handlers;
            handlers[MOVABLE_AIRBORNE](object, owner, position, sprite);
        }
    }
    return 0;
}

/* Update an actor that moves over the surface: collide it, let it fall or settle, have it react to the player, and
 * reset its sprite to the first height band unless one of the three surface motion routines is still its callback. */
void update_actor_surface_motion(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 surface_height;
    TownStateHandler actor_callback;
    HeightBandValues *values;

    surface_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(subject, motion);
    resolve_collider_overlaps(subject, motion);
    if (subject->contact_counts[1] == 0) {
        if (surface_height - motion->z.w.i >= 4) {
            set_actor_drop_state(actor, subject, motion, sprite);
        } else {
            stop_at_max_z(subject, motion, surface_height);
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            actor->state_callback = handle_stopped_actor_collisions;
        }
    }
    dispatch_town_object_contact_actions(actor, subject, motion, sprite);
    actor_callback = actor->state_callback;
    if (actor_callback != update_actor_surface_motion && actor_callback != handle_stopped_actor_collisions && actor_callback != update_actor_with_controlled_motion) {
        values = actor->animation_tables.bands;
        if (values != 0)
            sprite->source = values->sources[0];
    }
}

/* Runs handlers when any slot flag is set and copies the stored value for eligible states. */
void handle_stopped_actor_collisions(TownObjectRecord *state_owner, MovingCollider *update_target, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 slot;
    TownStateHandler current_state;
    HeightBandValues *values;

    for (slot = 0; slot < 6; slot++) {
        if (town_actor_control.collider.contact_counts[slot] != 0 || town_actor_control.queued_flags[slot] != 0) {
            break;
        }
    }
    if (slot < 6) {
        if (update_target->contact_counts[1] == 0) {
            set_actor_motion_state(state_owner, &update_target->head, position, sprite);
        }
        resolve_collider_overlaps(update_target, position);
        dispatch_town_object_contact_actions(state_owner, update_target, position, sprite);
    }
    current_state = state_owner->state_callback;
    if (current_state != update_actor_surface_motion && current_state != handle_stopped_actor_collisions && current_state != update_actor_with_controlled_motion) {
        values = state_owner->animation_tables.bands;
        if (values != 0) {
            sprite->source = values->sources[0];
        }
    }
}
