#include "shared/object_flags.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

/* Propagate the high flag bit and process each entry in the block. */
void update_block_sprite_entries(BlockSpriteBody *block) {
    s32 entry_index;

    if (*block->owner_flags & NODE_REMOVE) {
        NODE_HEADER(block)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    for (entry_index = 0; entry_index < block->entry_count; entry_index++) {
        advance_sprite_animation_and_textures(&block->entries[entry_index]);
    }
}
