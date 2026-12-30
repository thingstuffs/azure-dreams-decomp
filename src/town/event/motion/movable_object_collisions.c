/* Handles a town object's reactions to player contact, including contact while airborne. Updates collisions and
 * switches moving objects to falling or stopped states. */
#include "town/event/motion/movable_object_collisions.h"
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
#include "town/player/begin_town_player_actions.h"
#include "town/player/interaction_updates.h"
#include "town/player.h"
#include "town/player/input.h"

/* Runs a town object's reaction to the player: a face contact with a matching action returns 1; meeting an airborne
 * player runs MOVABLE_AIRBORNE. */
s32 dispatch_town_object_contact_actions(TownObjectRecord *object, MovingCollider *collider, ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    TownStateHandler *handlers;
    MovingCollider *control;
    void (*action_callback)();

    control = &town_actor_control.collider;

    if (control->head.selected == &collider->head) {
        s32 index = control->selected_face;
        if (collider->contact_counts[selected_face_owner_flag_indices[index]] != 0) {
            if (control->contact_counts[index] == 1) {
                if (town_player_record.action_callback == update_actor_input_actions) {
                    handlers = object->state_handlers;
                    handlers[MOVABLE_TOUCHED](object, collider, position, sprite);
                    return 1;
                }
            }
            if (town_player_record.action_callback == update_actor_with_interaction_state) {
                init_target_motion_state(object, collider, position, sprite);
                return 1;
            }
            if (town_player_record.action_callback == update_actor_movement_and_interaction) {
                if (town_actor_control.collider.selected_face == CONTACT_MIN_Z) {
                    init_target_motion(object, collider, position, sprite);
                    return 1;
                }
            }
        }
    }
    if (((town_actor_control.collider.contact_counts[CONTACT_MIN_Z] != 0) &&
         (town_actor_control.collider.slots[CONTACT_MIN_Z] == &collider->head)) ||
        ((collider->contact_counts[CONTACT_MAX_Z] != 0) &&
         (collider->slots[CONTACT_MAX_Z] == &town_actor_control.collider.head))) {
        action_callback = town_player_record.action_callback;
        if ((action_callback == update_player_jump_wind_up) ||
            (action_callback == update_player_fall_until_landing) ||
            (action_callback == steer_player_jump_to_apex)) {
            handlers = object->state_handlers;
            handlers[MOVABLE_AIRBORNE](object, collider, position, sprite);
        }
    }
    return 0;
}

/* Update an actor that moves over the surface: collide it, let it fall or settle, have it react to the player, and
 * reset its sprite to the first height band unless one of the three surface motion routines is still its callback. */
void update_actor_surface_motion(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion,
                                 SpriteFrameState *sprite) {
    s16 surface_height;
    TownStateHandler actor_callback;
    HeightBandValues *bands;

    surface_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(subject, motion);
    resolve_collider_overlaps(subject, motion);
    if (subject->contact_counts[CONTACT_MAX_Z] == 0) {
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
    if (actor_callback != update_actor_surface_motion && actor_callback != handle_stopped_actor_collisions &&
        actor_callback != update_actor_with_controlled_motion) {
        bands = actor->animation_tables.bands;
        if (bands != NULL)
            sprite->source = bands->sources[0];
    }
}

/* Resolve overlaps and dispatch contact actions for a stopped actor when any contact count or queued flag is set.
 * Outside the three motion handlers, use the first sprite source if the band table exists. */
void handle_stopped_actor_collisions(TownObjectRecord *state_owner, MovingCollider *collider, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    s32 slot;
    TownStateHandler current_state;
    HeightBandValues *bands;

    for (slot = 0; slot < CONTACT_FACE_COUNT; slot++) {
        if (town_actor_control.collider.contact_counts[slot] != 0 || town_actor_control.queued_flags[slot] != 0) {
            break;
        }
    }
    if (slot < CONTACT_FACE_COUNT) {
        if (collider->contact_counts[CONTACT_MAX_Z] == 0) {
            set_actor_motion_state(state_owner, &collider->head, position, sprite);
        }
        resolve_collider_overlaps(collider, position);
        dispatch_town_object_contact_actions(state_owner, collider, position, sprite);
    }
    current_state = state_owner->state_callback;
    if (current_state != update_actor_surface_motion && current_state != handle_stopped_actor_collisions &&
        current_state != update_actor_with_controlled_motion) {
        bands = state_owner->animation_tables.bands;
        if (bands != NULL) {
            sprite->source = bands->sources[0];
        }
    }
}
