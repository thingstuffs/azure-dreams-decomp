#include "common.h"
#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_frame_state.h"

/* End a frame group with a jump: the last entry before the next group (or the list end) continues at an entry of another
 * group. */
AnimationFrameEntry *init_slot_end_record(SpriteFrameState *sprite, s16 slot_index, s16 base_index, s16 entry_index)
{
    SpritePartList *table = &(*sprite->animation_resource)->parts;
    AnimationFrameEntry *record;
    AnimationFrameEntry *base;

    if ((u32)(slot_index + 1) < table->index) {
        record = table->list.groups[slot_index + 1].entries;
    } else {
        record = table->listEnd.entry;
    }

    record--;
    base = (*sprite->animation_resource)->parts.list.groups[base_index].entries;
    record->kind = 1;
    record->source.commands = (struct SpritePartCommand *)(base + entry_index);
    return record;
}
