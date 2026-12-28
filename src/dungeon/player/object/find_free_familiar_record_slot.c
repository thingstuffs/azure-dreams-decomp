#include "dungeon/player/familiar_record.h"
#include "common.h"
#include "dungeon/player/object.h"
#include "shared/game_state.h"


/* Return the index of the first unused entry, or -1 if all entries are occupied. */
s32 find_free_familiar_record_slot(void)
{
    FamiliarRecord *entry;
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
        if (index >= FAMILIAR_RECORD_COUNT) {
            break;
        }
    } while (1);

    result = -1;
    return result;
}
