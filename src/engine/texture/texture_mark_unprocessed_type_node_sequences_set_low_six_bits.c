#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * Walks type-two entry sequences, marks unprocessed roots with flag 8, and replaces each node
 * value low six bits with 14 through the node carrying terminator flag 0x80.
 */
void stamp_sprite_part_chain_values(SpritePartList *entries) {
    SpritePartCommand *node;
    AnimationFrameEntry *entry;
    volatile u16 *value_ptr;
    u32 masked_value;

    for (entry = (AnimationFrameEntry *)(entries->list.groups + entries->index); entry < entries->listEnd.entry; entry++) {
        if (entry->kind == 2) {
            node = entry->source.commands;
            masked_value = node->flags;
            if (!(masked_value & SPRITE_PART_CHANGED)) {
                node->flags = masked_value | SPRITE_PART_CHANGED;
                value_ptr = &node->tpage;
                do {
                    masked_value = (*value_ptr) & ~0x3F;
                    /* BYTES: the loop that runs once makes the add come before the second store, as in the original. */
                    do { *value_ptr = masked_value; } while (0);
                    *value_ptr = masked_value + 0xE;
                    value_ptr += sizeof(SpritePartCommand) / sizeof(*value_ptr);
                } while (!((node++)->flags & SPRITE_PART_LAST));
            }
        }
    }
}
