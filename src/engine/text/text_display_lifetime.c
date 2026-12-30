/* Empty display hooks and removal helpers for optional text buffers. */
#include "common.h"
#include "shared/sprite_part_command.h"
#include "slus.h"
#include "engine/resource.h"

/* Return without performing any work. */
void noop_release_notification(SpritePartTexture *glyphs) {
}

/* Release a glyph list that a menu part draws, when there is one. */
void flag_optional_object_for_removal(SpritePartTexture *glyphs) {
    if (glyphs != NULL) {
        flag_object_for_removal(glyphs);
    }
}

/* Mark the node of this body for removal, if there is a body. */
void flag_optional_object_for_removal_b(unsigned short *object) {
    if (object != NULL) {
        flag_object_for_removal(object);
    }
}

/* Return without performing any work. */
void noop_display_setup_hook(void) {
}
