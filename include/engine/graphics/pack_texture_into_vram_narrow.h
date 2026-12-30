#ifndef ENGINE_GRAPHICS_PACK_TEXTURE_INTO_VRAM_NARROW_H
#define ENGINE_GRAPHICS_PACK_TEXTURE_INTO_VRAM_NARROW_H

#include "common.h"
#include "shared/game_work.h"

#include "engine/graphics/pack_texture_into_vram_wide.h"

#include "engine/texture/packing_state.h"


/* Packs an image into the texture page region at (32, 128), decodes it, and uploads it. */

void pack_texture_into_vram_narrow(SpritePartCommand *part, SpriteBundle *bundle, s32 data_offset);

#endif
