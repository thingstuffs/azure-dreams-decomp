#include "common.h"
#include "engine/audio.h"
#include "slus/jtbl_8005EDA0.h"

/*
 * Selects a common-attribute type and byte field from the two selectors, then submits the record
 * to SpuSetCommonAttr.
 */
void set_cd_ext_reverb_or_mix(u8 type_group, u8 type_variant, u8 value) {
    SpuCommonAttr tagged_value;
    if (type_group == 0) {
        if (type_variant == 0) {
            tagged_value.mask = 0x200;
            tagged_value.cd.mix = value;
        } else {
            tagged_value.mask = 0x100;
            tagged_value.cd.reverb = value;
        }
    } else {
        if (type_variant == 0) {
            tagged_value.mask = 0x2000;
            tagged_value.ext.mix = value;
        } else {
            tagged_value.mask = 0x1000;
            tagged_value.ext.reverb = value;
        }
    }
    SpuSetCommonAttr(&tagged_value);
}
