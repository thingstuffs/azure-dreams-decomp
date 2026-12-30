#include "town.h"
#include "town/event/face_motion_data.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "shared/town_state.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/player/record.h"
#include "town/event/object.h"
#include "town/scene/motion.h"
#include "town/event.h"
#include "town/event/state.h"
#include "town/event/motion.h"
#include "town/player/input.h"

typedef void (*TownCallback)(TownObjectRecord *, struct MovingCollider *, ObjectPosition *, SpriteFrameState *);

/* Update a movable town object: while the player in input control presses one of its faces, shift both alike; then
 * let it fall or settle on the surface. */
void update_actor_with_controlled_motion(TownObjectRecord *actor, struct MovingCollider *subject,
                                         ObjectPosition *motion, SpriteFrameState *sprite) {
    MovingCollider *control = &town_actor_control.collider;
    ObjectNodeHeader *scene_node;
    TownPlayerRecord *player;
    void (**town_callback)();
    MotionDelta *x_deltas;
    MotionDelta *y_deltas;
    TownCallback actor_callback;
    s16 surface_height;
    s32 control_index;
    HeightBandValues *bands;

    if ((control->head.selected != &subject->head) ||
        ((control_index = control->selected_face), control->contact_counts[control_index] != 1) ||
        ((player = NODE_BODY(&scene_object_list_anchor)), (town_callback = &player->action_callback),
         (*town_callback != update_actor_input_actions))) {
        set_actor_motion_and_height_sprite(actor, &subject->head, motion, sprite);
    } else {
        scene_node = &scene_object_list_anchor;
        x_deltas = selected_face_motion_x_deltas;
        motion->x.w.i += x_deltas[control_index].x;
        y_deltas = selected_face_motion_y_deltas;
        motion->y.w.i += y_deltas[control->selected_face].x;
        scene_node->position->x.w.i += x_deltas[control->selected_face].x;
        scene_node->position->y.w.i += y_deltas[control->selected_face].x;
    }
    surface_height = get_min_surface_probe_capped(motion, &position_query_scratch);
    apply_bound_adjustments(subject, motion);
    resolve_collider_overlaps(subject, motion);
    if (subject->contact_counts[CONTACT_MAX_Z] == 0) {
        if (surface_height - motion->z.w.i >= 4) {
            set_actor_drop_state(actor, subject, motion, sprite);
        } else {
            stop_at_max_z(subject, motion, surface_height);
        }
    }

    actor_callback = actor->state_callback;
    if ((actor_callback != update_actor_surface_motion) &&
        (actor_callback != handle_stopped_actor_collisions) &&
        (actor_callback != update_actor_with_controlled_motion)) {
        bands = actor->animation_tables.bands;
        if (bands != NULL) {
            sprite->source = bands->sources[0];
        }
    }
}
