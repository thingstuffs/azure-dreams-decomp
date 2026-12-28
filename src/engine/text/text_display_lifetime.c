/* The start and the end of a text display. */
#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus.h"
#include "engine/resource.h"

/* Return without performing any work. */
void noop_release_notification(SpritePartTexture *glyphs) {
}

/* Release a glyph list that a menu part draws, when there is one. */
void flag_optional_object_for_removal(SpritePartTexture *glyphs)
{
    if (glyphs != NULL) {
        flag_object_for_removal(glyphs);
    }
}

/* Update the object when its pointer is non-NULL. */
void flag_optional_object_for_removal_b(unsigned short *object) {
    if (object != 0) {
        flag_object_for_removal(object);
    }
}

/* Return without performing any work. */
void noop_display_setup_hook(void) {
}
