#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame/state.h"
#include "shared/entity.h"
#include "town/minigame/gym.h"

/* Hide the gym sprite at pickup and show it again at the end. */
void toggle_gym_sprite_by_scene_phase(GymPhaseSpriteBody *body, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    GymState *controller = body->controller;

    if (controller->state == GYM_PICK_UP) {
        sprite->flags |= SPRITE_HIDDEN;
    }
    if (controller->state == GYM_END) {
        sprite->flags &= ~SPRITE_HIDDEN;
    }
}
