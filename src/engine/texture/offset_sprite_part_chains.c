#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/* Offsets the texture page and palette words of unprocessed kind-2 part chains and marks them processed. */
void offset_sprite_part_chains(SpritePartList *entries, u16 flagged_x_offset, u16 y_offset, u16 x_offset)
{
    AnimationFrameEntry *entry;
    SpritePartCommand *part;

    for (entry = (AnimationFrameEntry *)(entries->list.groups + entries->index); entry < entries->listEnd.entry; entry++) {
        if (entry->kind == 2) {
            part = entry->source.commands;
            if (!(part->flags & 8)) {
                part->flags |= 8;
                do {
                    if (part->flags & 0x40) {
                        part->tpage += flagged_x_offset;
                    } else {
                        part->tpage += x_offset;
                    }
                    if (!(part->flags & 0x20)) {
                        part->clut += y_offset;
                    }
                } while (!((part++)->flags & 0x80));
            }
        }
    }
}
