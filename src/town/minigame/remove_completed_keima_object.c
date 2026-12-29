#include "town/minigame/keima.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame.h"

void remove_completed_race_track_object(KeimaExitState *effect) {
    KeimaState *owner;

    owner = effect->owner;
    if (effect->phase == 0 && (owner->flags & KEIMA_CLOSE_DISPLAYS)) {
        NODE_MARK_REMOVE(effect);
    }
}
