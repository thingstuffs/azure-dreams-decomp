#include "engine/effect/resource_transition.h"
#include "common.h"
#include "engine/effect.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "shared/object_node.h"

/* Creates a transition task that runs dispatch_when_images_and_sound_ready, and on success makes the object load the
 * transition image next. */
void schedule_deferred_resource_transition(struct ResourceTransitionBody *body) {
    if (create_deferred_resource_transition_task(DEFERRED_FADE_OUT_AND_DISPATCH, 30,
                                                 dispatch_when_images_and_sound_ready, body) != NULL) {
        NODE_HEADER(body)->update_callback = load_transition_image_and_begin_data_read;
    }
}
