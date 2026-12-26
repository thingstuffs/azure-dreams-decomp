#include "common.h"
#include "engine/audio.h"
#include "sdk/libspu.h"

/*
 * Selects a common-attribute type and byte field from the two selectors, then submits the record
 * to SpuSetCommonAttr.
 */
void set_cd_ext_reverb_or_mix(u8 type_group, u8 type_variant, u8 value) {
    SpuCommonAttr tagged_value;
    if (type_group == 0) {
        if (type_variant == 0) {
            tagged_value.mask = SPU_COMMON_CDMIX;
            tagged_value.cd.mix = value;
        } else {
            tagged_value.mask = SPU_COMMON_CDREV;
            tagged_value.cd.reverb = value;
        }
    } else {
        if (type_variant == 0) {
            tagged_value.mask = SPU_COMMON_EXTMIX;
            tagged_value.ext.mix = value;
        } else {
            tagged_value.mask = SPU_COMMON_EXTREV;
            tagged_value.ext.reverb = value;
        }
    }
    SpuSetCommonAttr(&tagged_value);
}
