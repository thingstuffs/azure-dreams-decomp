/* SPU DMA callbacks, transfer direction flags, register pairs and voice key-on submission. */
#include "common.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "sdk/libetc.h"

/* Seven functions of src/slus/code.c that are compiled as part of the sound code. The declarations are the
 * same as there. */

#include "slus/data.h"


#include "engine/audio/spu/sound_register_helpers.h"

#include "../build/partition_sources/code__sound_tu_code.c"
