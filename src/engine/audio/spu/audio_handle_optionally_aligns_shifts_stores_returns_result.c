#include "engine/audio/spu/sound_register_helpers.h"

#include "engine/audio/spu.h"

/* Optionally aligns a value, shifts it, and stores or returns the result. */
s32 _spu_FsetRXXa(s32 index, u32 address)
{
    u32 shifted_value;

    if (spu_address_alignment_enabled != 0) {
        s32 alignment = spu_address_alignment;
        if (address % alignment != 0) {
            address += alignment;
            address &= ~spu_address_alignment_mask;
        }
    }

    shifted_value = address >> spu_address_unit_shift;

    switch (index) {
    case -1:
        return (u16)shifted_value;
    case -2:
        return address;
    default:
        spu_registers[index] = (u16)shifted_value;
        return address;
    }
}
