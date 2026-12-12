#include "common.h"
#include "engine/texture.h"
#include "engine/texture/slot_end.h"

/* Link the last entry before the next slot (or table end) to the selected target. */
void *init_slot_end_record(SlotLinkOwner *obj, s16 slot_index, s16 base_index, s16 entry_index)
{
    SlotLinkTable *table = *obj->table;
    SlotEndLink *record;
    SlotEndLink *base;

    if ((u32)(slot_index + 1) < table->count) {
        record = table->starts[slot_index + 1];
    } else {
        record = table->end;
    }

    record--;
    base = (*obj->table)->starts[base_index];
    record->kind = 1;
    record->target = base + entry_index;
    return record;
}
