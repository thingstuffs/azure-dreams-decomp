#ifndef ENGINE_TEXTURE_H
#define ENGINE_TEXTURE_H
/* Prototypes of the functions defined in src/engine/texture/. */

#include "engine/texture/sprite_resources.h"
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/sprite_frame_state.h"

/* One of the six resident sprite resource slots.  register_and_upload_three_slot_sprite_resource and register_and_upload_sprite_resource
 * store the loaded resource block (the get_sprite_resource_slot_buffer block that get_resource_block_index_from_address
 * maps back to the slot index) and its type id; the purge passes set bit 0 of flags, clear_marked_slot_entries zeroes
 * marked slots, retain_sprite_resource_in_cache clears the mark and find_free_sprite_resource_slot looks for an empty
 * resource word. */
typedef struct SpriteResourceSlot {
    /* 0x00 */ SpriteBundle *resource; /* loaded resource block; zero when the slot is free */
    /* 0x04 */ u16 flags;      /* bit 0: marked for purge */
    /* 0x06 */ s16 id;         /* resource type id, matched by find_sprite_resource_slot_by_id */
} SpriteResourceSlot;

extern SpriteResourceSlot sprite_resource_slots[6];

union CommandSlot;
struct ItemMenuPart;
union StorageVector;
void set_menu_part_vectors(struct ItemMenuPart **entries, union StorageVector *vector, s32 count);

struct SpritePartList;
struct SpriteFrameState;
struct AnimationFrameEntry;

/* build_reverse_indexed_chain.c */
struct ItemMenuPart *build_reverse_indexed_chain(void *table, const u8 *indices, s32 index_limit);

/* clear_marked_slot_entries.c */
void clear_marked_slot_entries(void);

/* flush_sprite_resource_slots.c */
void flush_sprite_resource_slots(void);

/* sprite_resource_slots.c */
s32 find_free_sprite_resource_slot(void);

s32 find_sprite_resource_slot_by_id(s32 resource_id);

/* set_palette_stp_bits.c */
void set_palette_stp_bits(u16 *palette, s32 groupCount, s32 contiguousMode);

/* mark_sprite_resource_for_purge.c */
void mark_sprite_resource_for_purge(s16 lookup_key);

/* mark_sprite_resources_for_purge.c */
void mark_sprite_resources_for_purge(void);

/* offset_sprite_part_chains.c */
void offset_sprite_part_chains(struct SpritePartList *entries, u16 flagged_tpage_offset, u16 clut_offset, u16 tpage_offset);

/* prepare_uncached_sprite_resource.c */
SpriteBundle *prepare_uncached_sprite_resource(s16 entity_index);

/* queue_sprite_resource_in_free_slot.c */
s32 queue_sprite_resource_in_free_slot(s32 resource_id);

/* queue_sprite_resource_slot_reads.c */
void queue_sprite_resource_slot_reads(int slot_index, int value);

/* lookup_masked_byte_table.c */

struct ActorRecord;
s32 get_actor_element_index(struct ActorRecord *actor);

/* relocate_sprite_metadata_pointers.c */
s32 relocate_sprite_metadata_pointers(SpriteBundle *bundle);

/* retain_sprite_resource_in_cache.c */
s32 retain_sprite_resource_in_cache(s16 resource_id);

/* upload_resource_queue_tiles.c */
SpriteBundle **load_and_publish_texture_resource_pair(int resource_id);
void upload_resource_queue_tiles(u32 unused_state);
void prepare_resource_queue_sprites(void);

/* select_indirect_table_entry.c */
void set_sprite_group_frame(SpriteFrameState *sprite, s16 table_index, s16 entry_index);

/* texture_build_a_byte_two_color_swapped_pattern_blocks_returns_base.c */
struct RECT;
union CommandSlot *build_panel_rectangle_packets(union CommandSlot *slot, const struct RECT *rect);

/* texture_handle_expands_six_bit_values_runs_one_four_bytes_until.c */
void expand_six_bit_runs(u8 *source, u8 *output);

/* texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags.c */
void texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(SpriteFrameState *sprite, s16 animation_index, s16 frame_index, s32 unused_context);

/* texture_mark_unprocessed_type_node_sequences_set_low_six_bits.c */
void set_sprite_parts_texture_page(struct SpritePartList *entries);

/* init_slot_end_record.c */
struct AnimationFrameEntry *init_slot_end_record(struct SpriteFrameState *sprite, s16 slot_index, s16 base_index, s16 entry_index);

/* texture_set_the_active_entries_matching_id_in_type_table_slots.c */
void set_animation_part_draw_callback_by_id(SpriteFrameState *sprite, SpritePartCallback callback, s32 entry_id);

/* The unflagged parts in queued and registered bundles use a common texture page offset. */
enum SpriteDefaultPageOffset {
    SPRITE_DEFAULT_PAGE_OFFSET = 0xD, /* Add this page offset to parts without SPRITE_PART_OTHER_PAGE */
};

#endif
