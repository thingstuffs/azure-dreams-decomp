#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/position.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"




/* Fades an effect in and out around an object event, then marks completion. */
void fade_scene_tile_across_terminal_phase(SceneTileObject *effect) {
    s16 state;
    s32 color;
    s32 faded_color;
    TownCollectionSequence *object;

    state = effect->state;
    object = effect->linked;

    switch (state) {
    case 0:
        if (object->state.s != 0xFF) {
            break;
        }
        effect->panel.flags &= 0xFFFD;
        effect->state++;
        break;
    case 1:
        color = effect->panel.color;
        if (color <= 0x40403F) {
            effect->panel.color = color + 0x80808;
        }
        if ((object->flags & TOWN_COLLECTION_FINISHED) == 0) {
            break;
        }
        effect->state++;
        break;
    case 2:
        faded_color = effect->panel.color + (s32)0xFFF7F7F8;
        effect->panel.color = faded_color;
        if (faded_color <= 0x80808) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}

/* MECHANISM: Retail is a frameless leaf; 0x80020358 is its local epilogue.
   State labels preserve block order and the jump delay-slot stores.
   Split state-1/state-2 values free $a0 for the object and yield $v1/$v0 roles. */
