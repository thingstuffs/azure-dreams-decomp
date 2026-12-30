#include "common.h"
#include "town/menu/state.h"
#include "town/menu/randomized_effect_motion_g00570.h"
#include "town/menu/state_callbacks_api.h"
/* Node update callback: hands the body, position and sprite the active-node pass supplies to the
 * handler in the body's first word (init_scattered_effect_sprite, which then installs
 * update_motion_and_reset_appearance; both take all three). */
void invoke_motion_burst_callback(RandomizedEffectMotionBody *body, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    body->callback(body, position, sprite);
}
