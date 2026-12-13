#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/dungeon_item_entries.h"
#include "engine/entity.h"
#include "dungeon/player/familiar_record.h"

/* Maps the selected entry's code from 0xD/0xF to 0xF/0xA for type 0x16. */
void map_familiar_spawn_variant_code(DungeonItemEntry *input)
{
    DungeonItemEntry *entrySelector = input;

    if (entrySelector->subtype == 0x16) {
        D_800E3E48_Entry *entries = familiar_record_storage;
        u8 entryCode = entries[entrySelector->flags & 0x1F].carried_item.subtype;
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
