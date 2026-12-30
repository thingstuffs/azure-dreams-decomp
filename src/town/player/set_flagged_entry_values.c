#include "common.h"
#include "shared/sprite_part_command.h"
#include "town/player.h"

/* Sets the callback of every callback sprite part in the command lists of a null-terminated array. */
void set_flagged_entry_values(SpritePartCommand **recordLists, SpritePartCallback callback) {
    s32 entryIndex;
    s32 isLastRecord;

    while (*recordLists != NULL) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word; tested as the member it is loaded as a byte. */
            if (*(u32 *)&(*recordLists)[entryIndex].flags & SPRITE_PART_CALLBACK) {
                (*recordLists)[entryIndex].data.callback = callback;
            }
            isLastRecord = (*recordLists)[entryIndex].flags & SPRITE_PART_LAST;
            entryIndex++;
        } while (!isLastRecord);
        recordLists++;
    }
}
