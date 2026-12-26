#include "common.h"

#include "engine/audio/slots.h"
#include "engine/audio/ram_block.h"
#include "slus/jtbl_80057A94.h"


/* Submit a value and record it when the request succeeds. */
s16 set_audio_bank(s16 value)
{
    SpuReverbAttr attributes;

    attributes.mask = SPU_REV_MODE;
    attributes.mode = value;
    if (SpuSetReverbModeParam(&attributes) != 0) {
        return -1;
    }
    sound_ram_reserve_mode[0] = value;
    return value;
}
