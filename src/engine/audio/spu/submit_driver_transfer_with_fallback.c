/* SPU buffer transfers using DMA commands or the transfer-FIFO fallback. */
#include "engine/audio/spu/sound_transfer_frontends.h"
#include "engine/audio/spu.h"



/* Writes a buffer to the current sound RAM transfer address and returns its size. */
s32 _spu_Fw(u8 *addr, u32 size)
{
    u8 *saved_addr = addr;
    s32 saved_size = size;

    if (spu_transfer_uses_fifo != 0) {
        _spu_FwriteByIO((u16 *)saved_addr, (u32)saved_size);
        return saved_size;
    }

    _spu_t(2, (s32)spu_transfer_address_units << spu_address_unit_shift);
    _spu_t(1);
    _spu_t(3, saved_addr, saved_size);
    return saved_size;
}

/* Uploads a buffer to the current SPU transfer address and returns its size. */
s32 _spu_Fr(s32 buffer_addr, s32 size)
{
    s32 upload_addr = buffer_addr;
    s32 upload_size = size;

    _spu_t(2, (s32)spu_transfer_address_units << spu_address_unit_shift);
    _spu_t(0);
    _spu_t(3, upload_addr, upload_size);

    return upload_size;
}
