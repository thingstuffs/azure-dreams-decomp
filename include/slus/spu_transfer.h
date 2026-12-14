#ifndef SLUS_SPU_TRANSFER_H
#define SLUS_SPU_TRANSFER_H

#include "common.h"

void _spu_FwriteByIO(u16 *src, u32 bytes_left);
s32 _spu_t(s32 command, ...);

#endif
