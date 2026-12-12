#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

/* Process an entry in state zero and propagate its linked status flag. */
void process_entry_and_raise_object_flag(FallingSceneLabel *entry) {
    FallingSceneController *owner;

    owner = entry->owner;
    if (entry->state == 0) {
        func_80058588(*entry->value_source, func_80071424(entry->text),
            entry->text);
        if (owner->flags & 2) {
            u16 *flags = &NODE_HEADER(entry)->flags;
            *flags |= 0x8000;
            scene_object_flags |= 0x8000;
        }
    }
}
