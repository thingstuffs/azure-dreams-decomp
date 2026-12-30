#include "common.h"
#include "engine/util.h"
#include "shared/sprite_part_command.h"

/* Moves a part command's texture corner by the rectangle's corner and takes the rectangle's size, when there is a rectangle. */
void offset_sprite_uv_and_copy_size(SpritePartTexture *destination, SpritePartTextureRect *source) {
    if (source != NULL) {
        destination->rect.u0 += source->u0;
        destination->rect.v0 += source->v0;
        destination->rect.width = source->width;
        destination->rect.height = source->height;
    }
}
