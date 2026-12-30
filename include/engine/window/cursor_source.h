#ifndef ENGINE_WINDOW_CURSOR_SOURCE_H
#define ENGINE_WINDOW_CURSOR_SOURCE_H

#include "engine/window/params.h"
#include "shared/sprite_part_command.h"

void copy_texture_descriptor_with_page_offsets(TEX_RECT *texture, SpritePartCommand *source,
                                               SpritePartCommand *destination);

#endif
