#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "town/minigame/gym.h"
#include "town/minigame/object.h"

/* Format the score and retire the row when the controller stops. */
void update_linked_four_column_number(GymSpriteObject *entry) {
    GymState *controller;

    controller = entry->controller;
    format_decimal_field_space_padded(*entry->value, 4, entry->text + 7);
    if (controller->state == 0) {
        NODE_HEADER(entry)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
