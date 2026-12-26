#include "common.h"
#include "engine/text/glyph_body.h"
#include "town/scene/flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/*
 * Counts the timer down and asks for the removal of the object when it reaches zero.
 * The mole game uses one copy for its labels and one for the panels behind them, whose timers stand at the same place.
 */
void decrement_timer_and_set_completion_flag(TextGlyphBody *object) {
    object->timer--;
    if (object->timer <= 0) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
