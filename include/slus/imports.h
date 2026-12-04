#ifndef SLUS_IMPORTS_H
#define SLUS_IMPORTS_H

#include "common.h"

#include "engine/graphics/sprite_animation.h"

/* Functions exported by the resident SLUS program to overlays. */
struct ObjectNodeHeader;
void unlink_node(struct ObjectNodeHeader *node);

#endif
