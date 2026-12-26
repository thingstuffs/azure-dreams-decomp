#include "common.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Set record and global flags when the display's state is zero and flag 8 of its controller is set. */
void old_tako_retire_label_on_exit(TextGlyphBody *text_display) {
    TownScoreCounterBody *controller = text_display->owner;
    if (text_display->state == 0) {
        if (controller->flags & TAKO_GAME_OVER) {
            u16 *flags = &NODE_HEADER(text_display)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
