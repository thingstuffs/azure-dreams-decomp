#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "town/minigame/position.h"
#include "town/minigame.h"

/* After the tako game is over, darkens the panel's color each update and marks it for removal once it is nearly
 * black. */
void fade_scene_tile_after_linked_flag(MenuLineBody *effect) {
    TakoMinigameState *linked_object;

    linked_object = effect->owner;

    switch (effect->state) {
    case 0:
        if (linked_object->flags & TAKO_GAME_OVER) {
            effect->state++;
        }
        break;

    case 1:
        effect->panel.color += 0xFFF7F7F8U;
        if (effect->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

}
