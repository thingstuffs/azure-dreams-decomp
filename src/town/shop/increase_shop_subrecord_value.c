#include "common.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"

typedef struct S_800B0824_0 {
    void (*unk_00)(ShopEmbeddedDataObject *);
    u8 pad_04[0xCC];
    void * unk_D0;
} S_800B0824_0;   /* arg0 in increase_shop_subrecord_value; pointer addresses record offset 0x10 */

typedef struct S_800B0824_1 {
    u8 pad_00[0x6];
    u16 unk_06;
} S_800B0824_1;

typedef struct S_800B0824_2 {
    u8 pad_00[0x6];
    u16 unk_06;
} S_800B0824_2;

/* Increase the subrecord value by 0x200, clamp it to 0x1000, and switch handlers at the limit. */
void increase_shop_subrecord_value(ShopEmbeddedDataObject *record_data) {
    S_800B0824_1 *subrecord;
    S_800B0824_2 *updated_subrecord;

    subrecord = record_data->subrecord_data;
    subrecord->unk_06 = (u16) (subrecord->unk_06 + 0x200);
    updated_subrecord = record_data->subrecord_data;
    if ((s16) updated_subrecord->unk_06 >= 0x1000) {
        updated_subrecord->unk_06 = 0x1000U;
        ((S_800B0824_0 *)((u8 *)record_data - 0x10))->unk_00 = &fade_shop_change_indicators;
    }
}
