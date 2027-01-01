#ifndef ENGINE_SPRITE_H
#define ENGINE_SPRITE_H
struct DungeonItemEntry;
/* Prototypes of the functions defined in src/engine/sprite/. */

#include "common.h"
#include "shared/sprite_part_command.h"

struct SpriteFrameState;
struct MenuSelectionBody;
struct SpriteBundle;

/* sprite_animation_and_texture_updates.c */
void advance_sprite_frame_sequence(struct SpriteFrameState *sprite);

/* Packed tile shared by the sprite packer and texture uploader. */
typedef SpritePartCommand SpritePackTile __attribute__((aligned(2)));

/* assign_and_upload_sprite_tiles.c */
enum SpriteTileOperation {
    SPRITE_TILE_UPLOAD = 0x1,
    SPRITE_TILE_PLACE = 0x2,
    SPRITE_TILE_PLACE_AND_UPLOAD = 0x3
};
void assign_and_upload_sprite_tiles(SpritePackTile *records, struct SpriteBundle **image_ref, s32 operation_flags);

/* allocate_entry_slots.c */
union StorageVector **alloc_entry_slots(void **entries, u32 size, s32 skip_limit);

/* submit_item_description_by_building_slots.c */
void submit_item_description_by_building_slots(struct DungeonItemEntry *item);

/* count_nonzero_word_prefix.c */
void *append_allocated_node_body(void **buffers, s32 scan_limit);

/* allocate_selection_menu_entry_buffers.c */
s32 alloc_selection_menu_entry_buffers(struct MenuSelectionBody *menu, s32 entry_count);

/* assign_sprite_pack_position.c */
void assign_sprite_pack_position(SpritePackTile *tile, struct SpriteBundle *unused_image);
void upload_tile_texture(SpritePackTile *tile, struct SpriteBundle *image, s32 data_offset);

/* Data declarations. */
#include "engine/texture/gp_split_storage.h"

/* alloc_entry_slots groups StorageVector records into fixed capacity banks. */
/* Divide the vector index by this capacity to choose its bank and use the remainder within it */
#define MENU_VECTORS_PER_BANK 21

#endif
