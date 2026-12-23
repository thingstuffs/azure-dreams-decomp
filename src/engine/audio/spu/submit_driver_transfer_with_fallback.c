/* SPU buffer transfers using DMA commands or the transfer-FIFO fallback. */
#include "engine/audio/spu/sound_transfer_frontends.h"
#include "engine/audio/spu.h"



/* Writes a buffer to the current sound RAM transfer address and returns its size. */
s32 _spu_Fw(u8 *addr, u32 size)
{
    if (spu_transfer_uses_fifo != 0) {
        _spu_FwriteByIO((u16 *)addr, size);
        return size;
    }

    _spu_t(2, spu_transfer_address_units << spu_address_unit_shift);
    _spu_t(1);
    _spu_t(3, addr, size);
    return size;
}

/* Uploads a buffer to the current SPU transfer address and returns its size. */
s32 _spu_Fr(s32 buffer_addr, s32 size)
{
    _spu_t(2, spu_transfer_address_units << spu_address_unit_shift);
    _spu_t(0);
    _spu_t(3, buffer_addr, size);

    return size;
}
