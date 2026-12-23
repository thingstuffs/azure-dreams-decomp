#include "common.h"
#include "shared/sprite_part_command.h"
#include "town/player.h"

/* Installs the callback in every command with flag 0x20 of each command list. */
void set_flagged_entry_values(SpritePartCommand **recordLists, SpritePartCallback callback)
{
    s32 entryIndex;
    s32 isLastRecord;

    while (*recordLists != 0) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word; tested as the member it is loaded as a byte. */
            if (*(u32 *)&(*recordLists)[entryIndex].flags & 0x20) {
                (*recordLists)[entryIndex].data.callback = callback;
            }
            isLastRecord = (*recordLists)[entryIndex].flags & 0x80;
            entryIndex++;
        } while (!isLastRecord);
        recordLists++;
    }
}
