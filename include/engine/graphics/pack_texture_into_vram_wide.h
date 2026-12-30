#ifndef ENGINE_GRAPHICS_PACK_TEXTURE_INTO_VRAM_WIDE_H
#define ENGINE_GRAPHICS_PACK_TEXTURE_INTO_VRAM_WIDE_H

#include "engine/graphics/texture_decode.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/sprite_part_command.h"
#include "engine/texture/sprite_part_list.h"


#include "engine/texture/packing_state.h"

/* Packs a texture into the atlas, decodes its data, and uploads it to VRAM. */

void pack_texture_into_vram_wide(SpritePartCommand *part, SpriteBundle *bundle, s32 data_offset);

#endif
