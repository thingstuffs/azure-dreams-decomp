#ifndef ENGINE_GRAPHICS_SPRITE_VISIBILITY_H
#define ENGINE_GRAPHICS_SPRITE_VISIBILITY_H

#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"

static __inline__ s32 sprite_has_visible_corner(const SpriteQuadPacket *quad) {
    /* Only the corners are tested: a quad that covers the screen with all four outside the margin is not drawn. */
    return SPRITE_ON_SCREEN(quad->xy0.parts.x, quad->xy0.parts.y) |
           SPRITE_ON_SCREEN(quad->xy1.parts.x, quad->xy1.parts.y) |
           SPRITE_ON_SCREEN(quad->xy2.parts.x, quad->xy2.parts.y) |
           SPRITE_ON_SCREEN(quad->xy3.parts.x, quad->xy3.parts.y);
}

#endif
