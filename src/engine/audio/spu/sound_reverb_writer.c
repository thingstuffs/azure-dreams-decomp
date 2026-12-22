#include "engine/audio/spu/sound_reverb.h"
#include "slus/sound_dma_lifecycle.h"

#include "engine/audio/spu.h"

/*
 * Writes the selected halfword parameters to spu_registers->reverb, or all 32 registers when the
 * mask is zero.
 */
void _spu_setReverbAttr(SoundReverbParameters *attributes) {
    s32 field_mask;
    s32 copy_all;

    field_mask = attributes->mask;
    copy_all = field_mask == 0;
    if ((copy_all != 0) || (field_mask & 1)) {
        spu_registers->reverb[0] = attributes->p04;
    }
    if ((copy_all != 0) || (field_mask & 2)) {
        spu_registers->reverb[1] = attributes->p06;
    }
    if ((copy_all != 0) || (field_mask & 4)) {
        spu_registers->reverb[2] = attributes->p08;
    }
    if ((copy_all != 0) || (field_mask & 8)) {
        spu_registers->reverb[3] = attributes->p0A;
    }
    if ((copy_all != 0) || (field_mask & 0x10)) {
        spu_registers->reverb[4] = attributes->p0C;
    }
    if ((copy_all != 0) || (field_mask & 0x20)) {
        spu_registers->reverb[5] = attributes->p0E;
    }
    if ((copy_all != 0) || (field_mask & 0x40)) {
        spu_registers->reverb[6] = attributes->p10;
    }
    if ((copy_all != 0) || (field_mask & 0x80)) {
        spu_registers->reverb[7] = attributes->p12;
    }
    if ((copy_all != 0) || (field_mask & 0x100)) {
        spu_registers->reverb[8] = attributes->p14;
    }
    if ((copy_all != 0) || (field_mask & 0x200)) {
        spu_registers->reverb[9] = attributes->p16;
    }
    if ((copy_all != 0) || (field_mask & 0x400)) {
        spu_registers->reverb[10] = attributes->p18;
    }
    if ((copy_all != 0) || (field_mask & 0x800)) {
        spu_registers->reverb[11] = attributes->p1A;
    }
    if ((copy_all != 0) || (field_mask & 0x1000)) {
        spu_registers->reverb[12] = attributes->p1C;
    }
    if ((copy_all != 0) || (field_mask & 0x2000)) {
        spu_registers->reverb[13] = attributes->p1E;
    }
    if ((copy_all != 0) || (field_mask & 0x4000)) {
        spu_registers->reverb[14] = attributes->p20;
    }
    if ((copy_all != 0) || (field_mask & 0x8000)) {
        spu_registers->reverb[15] = attributes->p22;
    }
    if ((copy_all != 0) || (field_mask & 0x10000)) {
        spu_registers->reverb[16] = attributes->p24;
    }
    if ((copy_all != 0) || (field_mask & 0x20000)) {
        spu_registers->reverb[17] = attributes->p26;
    }
    if ((copy_all != 0) || (field_mask & 0x40000)) {
        spu_registers->reverb[18] = attributes->p28;
    }
    if ((copy_all != 0) || (field_mask & 0x80000)) {
        spu_registers->reverb[19] = attributes->p2A;
    }
    if ((copy_all != 0) || (field_mask & 0x100000)) {
        spu_registers->reverb[20] = attributes->p2C;
    }
    if ((copy_all != 0) || (field_mask & 0x200000)) {
        spu_registers->reverb[21] = attributes->p2E;
    }
    if ((copy_all != 0) || (field_mask & 0x400000)) {
        spu_registers->reverb[22] = attributes->p30;
    }
    if ((copy_all != 0) || (field_mask & 0x800000)) {
        spu_registers->reverb[23] = attributes->p32;
    }
    if ((copy_all != 0) || (field_mask & 0x01000000)) {
        spu_registers->reverb[24] = attributes->p34;
    }
    if ((copy_all != 0) || (field_mask & 0x02000000)) {
        spu_registers->reverb[25] = attributes->p36;
    }
    if ((copy_all != 0) || (field_mask & 0x04000000)) {
        spu_registers->reverb[26] = attributes->p38;
    }
    if ((copy_all != 0) || (field_mask & 0x08000000)) {
        spu_registers->reverb[27] = attributes->p3A;
    }
    if ((copy_all != 0) || (field_mask & 0x10000000)) {
        spu_registers->reverb[28] = attributes->p3C;
    }
    if ((copy_all != 0) || (field_mask & 0x20000000)) {
        spu_registers->reverb[29] = attributes->p3E;
    }
    if ((copy_all != 0) || (field_mask & 0x40000000)) {
        spu_registers->reverb[30] = attributes->p40;
    }
    if ((copy_all != 0) || (field_mask < 0)) {
        spu_registers->reverb[31] = attributes->p42;
    }
}
