#include "common.h"
#include "engine/graphics.h"
#include "shared/menu_display.h"

/* The catalog supplies ItemMenuPart pointers and the pool builder supplies
 * MenuDisplayNode pointers. Both link the four-word display block at +4. */
void apply_display_block_defaults(void *table, s32 node_count) {
    MenuDisplayNode **nodes = table;
    s32 node_index;

    node_index = 0;
    if (node_count > 0) {
        do {
            (*nodes)->block->words[0] = display_block_defaults.words[0];
            (*nodes)->block->words[1] = display_block_defaults.words[1];
            (*nodes)->block->words[2] = display_block_defaults.words[2];
            node_index += 1;
            (*nodes)->block->words[3] = display_block_defaults.words[3];
            nodes += 1;
        } while (node_index < node_count);
    }
}
