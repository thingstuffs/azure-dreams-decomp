#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame/state.h"
#include "shared/entity.h"
#include "town/minigame/gym.h"

/* Toggle the phase sprite as the gym controller changes state. */
void toggle_gym_sprite_by_scene_phase(GymPhaseSpriteBody *body, ObjectPosition *unused, SpriteFrameState *object) {
    GymState *controller = body->controller;

    if (controller->state == 4) {
        object->flags = (u16) (object->flags | 0x80);
    }
    if (controller->state == 0xFF) {
        object->flags = (u16) (object->flags & 0xFF7F);
    }
}
