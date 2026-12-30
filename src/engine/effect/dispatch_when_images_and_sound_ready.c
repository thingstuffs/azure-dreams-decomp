#include "common.h"
#include "engine/effect/resource_transition.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/text.h"

/* If both flags are set, wait for readiness and return the selected callback's result; otherwise return zero. */
ObjectNodeHeader *dispatch_when_images_and_sound_ready(ResourceTransitionBody *body) {
    ObjectNodeHeader *result = NULL;

    if (body->image_ready != 0) {
        if (body->data_ready != 0) {
            while (is_sound_mode_unblocked() == 0) {
                service_sound_on_vsync_elapsed_change(SOUND_VSYNC_WIDE_ID);
            }
            result = effect_state_callbacks[body->callback_index](NODE_HEADER(body));
        }
    }
    return result;
}
