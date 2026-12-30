#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"

/* Relocates a sprite bundle's embedded and list pointers after it moves (its anchor differs from its address):
 * adds the byte delta to each and records the new anchor; returns the delta, zero if it had not moved. */
s32 relocate_sprite_metadata_pointers(SpriteBundle *bundle) {
    s32 delta;
    s32 entry_index;
    SpriteFrameGroup *group;
    AnimationFrameEntry *entry;

    delta = 0;
    if (bundle != bundle->anchor) {
        delta = (u8 *)bundle - (u8 *)bundle->anchor;
        bundle->anchor = bundle;
        /* These addresses can still be file offsets until they are adjusted here. */
        bundle->parts.list.offset += delta;
        bundle->parts.listEnd.offset += delta;
        bundle->image_data += delta;
        bundle->word_14 += delta;
        bundle->palette_offset += delta;
        group = bundle->parts.list.groups;
        for (entry_index = 0; entry_index < bundle->parts.group_count; entry_index++) {
            (group++)->offset += delta;
        }
        for (entry = (AnimationFrameEntry *)group; entry < bundle->parts.listEnd.entry; entry++) {
            entry->source.offset += delta;
        }
    }
    return delta;
}
