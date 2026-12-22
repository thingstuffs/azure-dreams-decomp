#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame/state.h"
#include "shared/entity.h"
#include "town/minigame/gym.h"

/* Toggle the phase sprite as the gym controller changes state. */
void toggle_gym_sprite_by_scene_phase(GymPhaseSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    GymState *controller = body->controller;

    if (controller->state == 4) {
        sprite->flags |= SPRITE_HIDDEN;
    }
    if (controller->state == 0xFF) {
        sprite->flags &= ~SPRITE_HIDDEN;
    }
}
