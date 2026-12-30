#ifndef ENGINE_SPRITE_H
#define ENGINE_SPRITE_H
struct DungeonItemEntry;
/* Prototypes of the functions defined in src/engine/sprite/. */

#include "common.h"

struct SpriteFrameState;
struct MenuSelectionBody;
struct SpriteBundle;

/* sprite_animation_and_texture_updates.c */
void advance_sprite_frame_sequence(struct SpriteFrameState *sprite);

/* Packed tile shared by the sprite packer and texture uploader. */
typedef struct SpritePackTile {
    u8 flags;
    u8 pad_01[3];
    u16 page_bits;
    u8 pad_06[2];
    u8 image_x;
    u8 image_y;
    u8 width_minus_one;
    u8 height_minus_one;
} SpritePackTile;

/* assign_and_upload_sprite_tiles.c */
void assign_and_upload_sprite_tiles(SpritePackTile *records, struct SpriteBundle **image_ref, s32 operation_flags);

/* allocate_entry_slots.c */
union StorageVector **allocate_entry_slots(void **entries, u32 size, s32 skip_limit);

/* submit_item_description_by_building_slots.c */
void submit_item_description_by_building_slots(struct DungeonItemEntry *item);

/* count_nonzero_word_prefix.c */
void *append_allocated_node_body(void **buffers, s32 scan_limit);

/* allocate_selection_menu_entry_buffers.c */
s32 allocate_selection_menu_entry_buffers(struct MenuSelectionBody *menu, s32 entry_count);

/* assign_sprite_pack_position.c */
void assign_sprite_pack_position(SpritePackTile *tile, struct SpriteBundle *unused_image);
void upload_tile_texture(SpritePackTile *tile, struct SpriteBundle *image, s32 data_offset);

/* Data declarations. */
#include "engine/texture/gp_split_storage.h"

/* allocate_entry_slots groups StorageVector records into fixed capacity banks. */
enum MenuVectorBankSize {
    /* Divide the vector index by this capacity to choose its bank and use the remainder within it */
    MENU_VECTORS_PER_BANK = 21,
};

#endif
