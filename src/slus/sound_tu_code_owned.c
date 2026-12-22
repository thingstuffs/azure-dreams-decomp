/* SPU DMA callbacks, transfer direction flags, register pairs and voice key-on submission. */
#include "common.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "sdk/libetc.h"

/* Seven functions of src/slus/code.c that are compiled as part of the sound code. The declarations are the
 * same as there. */

#include "slus/data.h"


typedef struct {
    u8 pad[0x1AA];
    u16 field_1AA;
} TargetStruct;

typedef struct {
    TargetStruct *ptr;
    u32 pad2[2]; /* pad2 only makes the type larger on purpose; without it the access to spu_registers does not match. */
} D_80079958_t;

extern D_80079958_t spu_registers;

#include "../build/partition_sources/code__sound_tu_code.c"
