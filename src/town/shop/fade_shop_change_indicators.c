#include "common.h"
#include "engine/graphics.h"
#include "shared/item_menu.h"
#include "town/shop.h"
#include "town/shop/item/update_item_menu_record_g01150.h"

typedef struct S_800B07D0_2 {
    u8 pad_00[0x74];
    ItemMenuPart *unk_74;
    ItemMenuPart *unk_78;
} S_800B07D0_2;   /* Advances the embedded stream and fades the two linked indicators according to the record flags. */

   /* Process the embedded data and pass the record flag bits to its two linked handles. */
void fade_shop_change_indicators(ShopEmbeddedDataObject *record) {
    advance_timed_tagged_stream(record->embedded_stream_storage + 8);
    fade_color_to_gray(((S_800B07D0_2 *)(record->embedded_data))->unk_74, record->flags_1C & 2);
    fade_color_to_gray(((S_800B07D0_2 *)(record->embedded_data))->unk_78, record->flags_1C & 1);
}
