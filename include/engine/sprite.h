#ifndef ENGINE_SPRITE_H
#define ENGINE_SPRITE_H
struct DungeonItemEntry;
/* Prototypes of the functions defined in src/engine/sprite/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct SpriteFrameState;
struct MenuSelectionBody;
struct SpriteBundle;

/* advance_actor_step_sequence.c */
void advance_actor_step_sequence(struct SpriteFrameState *sprite);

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

/* advance_scroll_and_upload_images.c */
void process_sprite_scroll_and_texture_uploads(SpritePackTile *records, struct SpriteBundle **image_ref, s32 operation_flags);

/* allocate_entry_slots.c */
s32 *allocate_entry_slots(s32 *entries, u32 size, s32 skip_limit);

/* get_item_name_with_fallback_pair.c */
void get_item_name_with_fallback_pair(struct DungeonItemEntry *object);

/* count_nonzero_word_prefix.c */
void *append_allocated_node_body(s32 *values, s32 lookup_key);

/* allocate_selection_menu_entry_buffers.c */
s32 allocate_selection_menu_entry_buffers(struct MenuSelectionBody *state, s32 allocation_arg);

/* assign_sprite_pack_position.c */
void assign_sprite_pack_position(SpritePackTile *state, struct SpriteBundle *unused_image);
void upload_tile_texture(SpritePackTile *tile, struct SpriteBundle *image, s32 data_offset);

/* Data declarations. */
#include "engine/texture/gp_split_storage.h"

#endif
