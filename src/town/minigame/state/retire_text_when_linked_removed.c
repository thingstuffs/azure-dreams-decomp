#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/minigame/keima.h"
#include "town/minigame/object.h"

/* Propagate bit 15 from the linked record when the record status is zero. */
void retire_text_when_linked_removed(TownTextSpriteInit *record) {
    KeimaSelectionMenu *menu = record->owner;

    if (record->state == 0 &&
        (menu->flags & 0x8000) != 0) {
        NODE_HEADER(record)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
