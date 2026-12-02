#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/dungeon_item_entries.h"
#include "engine/entity.h"

typedef struct {
    u8 pad_0x00[0x48];
    u8 field_0x48;
    u8 pad_0x49[0x8C - 0x49];
} S_800E3E48;


extern S_800E3E48 familiar_record_storage[];

/* Maps the selected entry's code from 0xD/0xF to 0xF/0xA for type 0x16. */
void map_familiar_spawn_variant_code(DungeonItemEntry *input)
{
    DungeonItemEntry *entrySelector = input;

    if (entrySelector->unk_00 == 0x16) {
        S_800E3E48 *entries = familiar_record_storage;
        u8 entryCode = entries[entrySelector->unk_03 & 0x1F].field_0x48;
        u8 mappedCode;

        if (entryCode == 0xD) {
            mappedCode = 0xF;
        } else if (entryCode == 0xF) {
            mappedCode = 0xA;
        } else {
            return;
        }
        entity_spawn_variant_code = mappedCode;
    }
}
