#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/scene/object.h"

typedef struct S_806D2BB8_1 {
    s32 unk_00;
    s32 *unk_04;
    u8 pad_08[0x4];
    s32 unk_0C;
} S_806D2BB8_1;


extern M2C_UNK D_80017008;

/* Gets an entry by its masked key and initializes its offset slot if empty. */
void *get_or_init_masked_entry(void *context, TownObjectSet *descriptor) {
    s32 entry_key;
    s32 *slot_addr;
    void *result;
    S_806D2BB8_1 *entry;

    entry_key = descriptor->flags & 0x3FFF0000;
    entry = find_entry_by_paired_key(context, entry_key);
    result = entry;
    if (entry->unk_04 == NULL) {
        *descriptor->cd_header = (descriptor->data - (s8 *) &D_80017008) + 4;
        slot_addr = descriptor->cd_header;
        entry->unk_00 = entry_key;
        entry->unk_0C = 0;
        entry->unk_04 = slot_addr;
    }
    return result;
}
