#include "common.h"
#include "town/scene/effect.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "shared/object_node_flags.h"

/* Waits for linked flag 8, then decreases field +8 until the object is marked for removal. */
void fade_effect_color_until_done(RisingScoreFade *effect) {
    TownScoreCounterBody *controller;
    s32 state;

    state = effect->state;
    controller = effect->controller;
    switch (state) {
    case 0:
        if (controller->flags & 8) {
            effect->state++;
        }
        break;
    case 1:
        effect->color -= 0x80808;
        if (effect->color <= 0x80808) {
            u16 *flags = &NODE_HEADER(effect)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
        break;
    }
}
