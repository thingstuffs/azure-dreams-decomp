#include "common.h"
#include "engine/util.h"
#include "shared/sprite_part_command.h"

/* Moves a part command's texture corner by the rectangle's corner and takes the rectangle's size, when there is a rectangle. */
void add_byte_pair_and_copy_byte_pair(SpritePartTexture *destination, SpritePartTextureRect *source) {
    if (source != 0) {
        destination->u0 += source->u0;
        destination->v0 += source->v0;
        destination->width = source->width;
        destination->height = source->height;
    }
}
