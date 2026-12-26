#include "common.h"
#include "town/scene/effect.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Waits for linked flag 8, then darkens the panel until the object is marked for removal. */
void old_tako_fade_tile_on_exit(MenuLineBody *effect) {
    TownScoreCounterBody *controller;
    s32 state;

    state = effect->state;
    controller = effect->owner;
    switch (state) {
    case 0:
        if (controller->flags & TAKO_GAME_OVER) {
            effect->state++;
        }
        break;
    case 1:
        effect->panel.color -= 0x80808;
        if (effect->panel.color <= 0x80808) {
            u16 *flags = &NODE_HEADER(effect)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
