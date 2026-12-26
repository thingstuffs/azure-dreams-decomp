#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/minigame/object.h"

/* Set object and global flags when the state is zero and the game is over. */
void retire_scene_label_after_completion_flag(TextGlyphBody *label) {
    MoleGameController *owner = label->owner;

    if (label->state == 0 &&
        (owner->flags & MOLE_GAME_OVER) != 0) {
        NODE_MARK_REMOVE(label);
    }
}
