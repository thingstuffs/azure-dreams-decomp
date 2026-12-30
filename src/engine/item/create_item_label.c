#include "common.h"
#include "engine/item.h"
#include "engine/resource.h"
#include "shared/sprite_part_command.h"

/* alloc_node_body forwards to create_node_with_optional_removal_counter and passes its return value on. */

/* format_item_amount_and_marks: init routine for the freshly-allocated 0x104-byte object,
 * takes the object pointer and this function's original argument. Returns
 * nonzero on success. */

/* Allocates and initializes a 0x104-byte object, returning NULL on failure. */
SpritePartTexture *create_item_label(struct DungeonItemEntry *item) {
    SpritePartTexture *glyphs;

    glyphs = alloc_node_body(0x104);
    if (glyphs != NULL) {
        if (format_item_amount_and_marks(glyphs, item) == NULL) {
            flag_object_for_removal(glyphs);
            glyphs = NULL;
        }
    }
    return glyphs;
}
