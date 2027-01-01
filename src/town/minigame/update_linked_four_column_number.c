#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "town/minigame/gym.h"
#include "town/minigame/object.h"

/* Format the score and retire the row when the controller stops. */
void update_linked_four_column_number(TextGlyphBody *sprite_object) {
    GymState *controller;

    controller = sprite_object->owner;
    format_decimal_field_space_padded(*sprite_object->number, 4, sprite_object->text + 7);
    if (controller->state == GYM_BEGIN) {
        NODE_MARK_REMOVE(sprite_object);
    }
}
