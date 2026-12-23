#include "dungeon/system/town_map_entry_processor_g00214.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "town/map/town_map_calls.h"

/*
 * Processes the current entry and increments its index; at 128, clears town_map_processor and sets
 * local and global removal flags.
 */
void advance_index_and_mark_completion(TownMapEntryProcessorBody *processor) {
    pack_map_row_into_table(processor->current_index);
    processor->current_index++;
    if (processor->current_index >= 0x80) {
        NODE_HEADER(processor)->flags |= NODE_REMOVE;
        town_map_processor = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Allocates a node, initializes its callback and field, and saves the field pointer. */
void create_town_map_entry_processor(void) {
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    if (node != NULL) {
        TownMapEntryProcessorBody *processor = NODE_BODY(node);

        node->update_callback = advance_index_and_mark_completion;
        processor->current_index = 0;
        town_map_processor = processor;
    }
}
