#ifndef ENGINE_UTIL_H
#define ENGINE_UTIL_H
/* Prototypes of the functions defined in src/engine/util/. */

#include "common.h"
#include "engine/camera/interpolation.h"

struct NodeRemovalCounter;
struct Vec3s;
struct ViewSlotWork;

/* reset_sequence_track_state.c */
void reset_sequence_track_state(void);

/* alloc_object.c */
struct SpritePartTexture *create_label_glyph_entries(const char *text, s32 glyph_style);
void *func_8004DC14(const char *text, s32 glyph_style);

/* add_byte_pair_and_copy_byte_pair.c */
struct SpritePartTextureRect;
void offset_sprite_uv_and_copy_size(struct SpritePartTexture *destination, struct SpritePartTextureRect *source);

/* alloc_pointer_pool.c */
void *alloc_pointer_pool(void **pool_slot, s32 record_count);
void *func_80048EE4(void **pool, s32 record_count);

/* bcd_to_int.c */
s32 bcd_to_int(s32 packed_bcd);

/* copy_view_source_position.c */
void copy_view_source_position(struct ViewSlotWork *work);

/* get_sequence_slot_gains.c */
void get_sequence_slot_gains(short index, int unused, unsigned short *left_gain, unsigned short *right_gain);

/* entry_sort_entries_by_key.c */
s32 reserve_sound_ram_region(s32 size);

/* format_int_space_padded.c */
char *format_int_space_padded(int value, unsigned short width, char *buf);

/* flag_removal_when_value_zero.c */
void flag_removal_when_value_zero(void *body, struct NodeRemovalCounter *counter);

#include "engine/util/field_buffer.h"

/* reverse_bytes.c */
void *reverse_bytes(u8 *buf, u16 len);

/* advance_camera_interpolation.c */
void advance_camera_interpolation(struct ViewSlotWork *work);

/* lookup_resident_byte_by_key.c */
s32 lookup_resident_byte_by_key(s32 key);

/* set_packed_2bit_flag.c */
void set_packed_2bit_flag(s32 field_index, s32 flag);

/* sort_sound_ram_blocks.c */
void sort_sound_ram_blocks(void);

/* table_handle_assign_consecutive_byte_data_blocks_items_selected_category_index.c */
void assign_item_category_data_blocks(void);

/* table_handle_decrements_counter_sets_preceding_halfword_global_flag_bit_remains.c */
void decrement_and_flag_removal_if_nonzero(void *body, struct NodeRemovalCounter *counter);

/* uint_to_dec_str.c */
char *uint_to_dec_str(u32 num, char *buf);

#include "shared/entity.h"
s32 take_status_slot_value(ActorRecord *actor, s8 type);

s32 compare_record_sort_weights(void *left, void *right);

/* The first argument of set_packed_2bit_flag selects a pair of bits in GameState.catalog_flags. */
enum CatalogFlagIndex {
    CATALOG_FLAG_TAKO = 0x3C, /* Unlock the Tako entry when the game starts */
    CATALOG_FLAG_SNOWBALL_FIRST = 0x3D, /* Unlock the first of the two entries marked at snowball startup */
    CATALOG_FLAG_SNOWBALL_SECOND = 0x3E, /* Unlock the second of the two entries marked at snowball startup */
    CATALOG_FLAG_MOLE = 0x3F, /* Unlock the mole entry when the game starts */
};

/* The second argument of set_packed_2bit_flag controls which bits are added to a catalog entry. */
enum CatalogMark {
    CATALOG_MARK_AVAILABLE = 0, /* Set the availability bit and preserve the other bit */
    CATALOG_MARK_REGISTERED = 1, /* Mark a monster as available and registered when it joins the town roster */
};

#endif
