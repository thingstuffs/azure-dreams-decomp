#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "town/minigame/state.h"


/* Set object and global flags when the state is zero and subobject bit 3 is set. */
void retire_scene_label_after_exit_flag(TakoLabelBody *label, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s16 state = label->state;
    TakoMinigameState *sub = label->parent;

    if (state == 0 && (sub->flags & 8)) {
        NODE_MARK_REMOVE(label);
    }
}
