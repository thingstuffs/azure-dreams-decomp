#include "common.h"

#include "town/menu/motion.h"
#include "town/menu/object.h"
#include "shared/direction.h"

/* Initializes the object's items in reverse order and sets its default fields. */
s32 initialize_object_items_in_reverse(struct DoorTransitionEffect *effect, struct ObjectPosition *origin, s32 item_count) {
    struct ObjectNodeHeader **items;
    s32 remaining;

    remaining = item_count;
    items = effect->children;
    while (remaining > 0) {
        remaining--;
        items[remaining] = create_shaded_primitive_object(effect, remaining, origin);
        if (items == 0) {
            return remaining + 1;
        }
    }

    effect->angle_x = 0;
    effect->angle_y = ANGLE_HALF_TURN;
    effect->angle_z = 0;
    effect->extent = 0x180;
    effect->intensity = 0;
    effect->timer = 0;
    effect->brightness = 0xFF;
    effect->texture_x = 0x340;
    effect->texture_y = 0;
    effect->texture_width = 0x80;
    effect->texture_height = 0x80;
    effect->half_width = 0x80;
    effect->half_height = 0xA0;
    effect->finished = 0;
    return 0;
}
