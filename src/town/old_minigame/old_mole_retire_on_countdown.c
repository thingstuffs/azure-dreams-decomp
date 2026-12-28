#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Count down the text label's timer and mark the label for removal when it runs out. */
void old_mole_retire_on_countdown(TextGlyphBody *label) {
    u16 countdown;

    countdown = --label->timer;
    if ((countdown << 0x10) <= 0) {
        u16 *flags = &NODE_HEADER(label)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
