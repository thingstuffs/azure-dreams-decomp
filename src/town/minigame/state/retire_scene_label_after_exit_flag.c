#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "town/minigame/state.h"

/* Remove a state-zero label when the Tako game ends. */
void retire_scene_label_after_exit_flag(TextGlyphBody *label, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite) {
    s16 state = label->state;
    TakoMinigameState *controller = label->owner;

    if (state == 0 && (controller->flags & TAKO_GAME_OVER)) {
        NODE_MARK_REMOVE(label);
    }
}
