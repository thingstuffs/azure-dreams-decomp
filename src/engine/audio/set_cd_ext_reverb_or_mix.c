#include "common.h"
#include "engine/audio.h"
#include "sdk/libspu.h"

/* Sets the mix or reverb switch of CD audio (external_input 0) or external audio: use_reverb 0 is the mix, else the
 * reverb.
 */
void set_cd_ext_reverb_or_mix(u8 external_input, u8 use_reverb, u8 enabled) {
    SpuCommonAttr attributes;
    if (external_input == AUDIO_INPUT_CD) {
        if (use_reverb == 0) {
            attributes.mask = SPU_COMMON_CDMIX;
            attributes.cd.mix = enabled;
        } else {
            attributes.mask = SPU_COMMON_CDREV;
            attributes.cd.reverb = enabled;
        }
    } else {
        if (use_reverb == 0) {
            attributes.mask = SPU_COMMON_EXTMIX;
            attributes.ext.mix = enabled;
        } else {
            attributes.mask = SPU_COMMON_EXTREV;
            attributes.ext.reverb = enabled;
        }
    }
    SpuSetCommonAttr(&attributes);
}
