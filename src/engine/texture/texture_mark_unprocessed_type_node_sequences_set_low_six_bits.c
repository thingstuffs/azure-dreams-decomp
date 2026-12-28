#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * In each type-2 part list not yet marked changed, marks it and sets the low six bits of every part's texture page to
 * 14.
 */
void set_sprite_parts_texture_page(SpritePartList *entries) {
    SpritePartCommand *node;
    AnimationFrameEntry *entry;
    volatile u16 *value_ptr;
    u32 masked_value;

    for (entry = (AnimationFrameEntry *)(entries->list.groups + entries->group_count); entry < entries->listEnd.entry; entry++) {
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
