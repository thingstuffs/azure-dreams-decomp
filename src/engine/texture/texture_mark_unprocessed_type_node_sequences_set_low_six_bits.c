#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * Walks type-two entry sequences, marks unprocessed roots with flag 8, and replaces each node
 * value low six bits with 14 through the node carrying terminator flag 0x80.
 */
void stamp_sprite_part_chain_values(SpritePartList *entries) {
    u8 *entry_pos;
    u8 *list = entries->list;
    SpritePartCommand *node;
    SpritePartListEntry *entry;
    volatile u16 *value_ptr;
    u16 value;
    u32 masked_value;
    signed char value_mask;

    entry_pos = list + (entries->index << 2);
    if (entry_pos < entries->listEnd) {
        entry = (SpritePartListEntry *)entry_pos;
        value_mask = ~0x3F;
        do {
            if (entry->kind == 2) {
                node = entry->parts;
                masked_value = node->flags;
                if (!(masked_value & 8)) {
                    node->flags = masked_value | 8;
                    value_ptr = &node->tpage;
                    do {
                        value = *value_ptr;
                        masked_value = value & value_mask;
                        /* BYTES: Loop note = full sched barrier: the second store is not ready one tick, so the add wins the sched2 hazard tie as in retail. */
                        do { *value_ptr = masked_value; } while (0);
                        *value_ptr = masked_value + 0xE;
                        value_ptr += sizeof(SpritePartCommand) / sizeof(*value_ptr);
                    } while (!((node++)->flags & 0x80));
                }
            }
            entry++;
            entry_pos += 8;
        } while (entry_pos < entries->listEnd);
    }
}
