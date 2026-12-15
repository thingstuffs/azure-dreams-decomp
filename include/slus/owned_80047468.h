#ifndef SLUS_OWNED_80047468_H
#define SLUS_OWNED_80047468_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "shared/game_work.h"

#include "slus/owned_80047338.h"

#include "engine/texture/packing_state.h"


/* Packs an image into the texture page region at (32, 128), decodes it, and uploads it. */

void pack_texture_into_vram_narrow(SpritePartCommand *part, SpriteBundle *bundle, s32 data_offset);

#endif
