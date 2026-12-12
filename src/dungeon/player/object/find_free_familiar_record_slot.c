#include "dungeon/player/familiar_record.h"
#include "common.h"
#include "dungeon/player/object.h"


/* Return the index of the first unused entry, or -1 if all entries are occupied. */
s32 find_free_familiar_record_slot(void)
{
    D_800E3E48_Entry *entry;
    s32 index;
    s32 result;

    index = 0;
    entry = familiar_record_storage;
    do {
        if (entry->species == 0) {
            result = index;
            return result;
        }

        index++;
        entry++;
        if (index >= 0x14) {
            break;
        }
    } while (1);

    result = -1;
    return result;
}
