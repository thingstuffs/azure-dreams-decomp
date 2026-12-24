#include "common.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "shared/object_node_flags.h"

/* Set record and global flags when the display's state is zero and flag 8 of its controller is set. */
void set_record_flags_when_linked(RisingScoreTextDisplay *text_display) {
    TownScoreCounterBody *controller = text_display->controller;
    if (text_display->state == 0) {
        if (controller->flags & 8) {
            u16 *flags = &NODE_HEADER(text_display)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
    }
}
