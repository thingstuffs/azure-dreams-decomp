#include "common.h"
#include "engine/item.h"
#include "engine/resource.h"

/* allocate_node_body forwards to create_node_with_optional_removal_counter and passes its return value on. */

/* format_item_amount_and_marks: init routine for the freshly-allocated 0x104-byte object,
 * takes the object pointer and this function's original argument. Returns
 * nonzero on success. */

/* flag_object_for_removal sets the removal bit in the node header and the global pending-removal flag. */

/* Allocates and initializes a 0x104-byte object, returning NULL on failure. */
void *create_item_label(struct DungeonItemEntry *item)
{
    void *object;

    object = allocate_node_body(0x104);
    if (object != 0) {
        if (format_item_amount_and_marks(object, item) == 0) {
            flag_object_for_removal(object);
            object = 0;
        }
    }
    return object;
}
