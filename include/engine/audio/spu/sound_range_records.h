#ifndef SLUS_SOUND_RANGE_RECORDS_H
#define SLUS_SOUND_RANGE_RECORDS_H
#include "sdk/libspu.h"

#include "common.h"

typedef struct SpuRamBlock {
    u32 flags;
    u32 size;
} SpuRamBlock;

extern s32 spu_address_unit_shift;
extern s32 spu_ram_block_record_count;
extern s32 D_800799B8;
extern SpuRamBlock *spu_ram_block_records;


#endif
