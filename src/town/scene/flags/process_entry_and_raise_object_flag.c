#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"

/* Process an entry in state zero and propagate its linked status flag. */
void process_entry_and_raise_object_flag(FallingSceneLabel *label) {
    FallingSceneController *owner;

    owner = label->owner;
    if (label->state == 0) {
        format_decimal_field_space_padded_80058588(*label->value_source, strlen_80071424(label->text),
            label->text);
        if (owner->flags & 2) {
            u16 *flags = &NODE_HEADER(label)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
    }
}
