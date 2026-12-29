#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/position.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"




/* Fade in the snowball end panel, then fade it out and remove it when the sequence finishes. */
void fade_scene_tile_across_terminal_phase(MenuLineBody *effect) {
    s16 state;
    s32 color;
    s32 faded_color;
    TownCollectionSequence *sequence;

    state = effect->state;
    sequence = effect->owner;

    switch (state) {
    case 0:
        if (sequence->state != SNOWBALL_END) {
            break;
        }
        effect->panel.flags &= ~MENU_LINE_HIDDEN;
        effect->state++;
        break;
    case 1:
        color = effect->panel.color;
        if (color <= 0x40403F) {
            effect->panel.color = color + 0x80808;
        }
        if ((sequence->flags & TOWN_COLLECTION_FINISHED) == 0) {
            break;
        }
        effect->state++;
        break;
    case 2:
        faded_color = effect->panel.color + 0xFFF7F7F8;
        effect->panel.color = faded_color;
        if (faded_color <= 0x80808) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}

/* The two fading cases use separate color variables, to match the original. */
