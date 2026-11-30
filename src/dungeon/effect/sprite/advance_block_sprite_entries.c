#include "shared/object_flags.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

extern struct {
    s32 value;
    s32 pad[2];
} D_800814A0;

/* Propagate the high flag bit and process each entry in the block. */
void advance_block_sprite_entries(BlockSpriteBody *block) {
    s32 entry_index;

    if (*block->owner_flags & 0x8000) {
        NODE_HEADER(block)->flags |= NODE_REMOVE;
        D_800814A0.value |= OBJECT_REMOVE_PENDING;
    }

    for (entry_index = 0; entry_index < block->entry_count; entry_index++) {
        advance_sprite_animation_and_textures(&block->entries[entry_index]);
    }
}
