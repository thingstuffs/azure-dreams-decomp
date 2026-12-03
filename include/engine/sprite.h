#ifndef ENGINE_SPRITE_H
#define ENGINE_SPRITE_H
struct DungeonItemEntry;
/* Prototypes of the functions defined in src/engine/sprite/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct S_800477F4_Actor;
struct S_80048660;
struct MenuSelectionBody;

/* advance_actor_step_sequence.c */
void advance_actor_step_sequence(struct S_800477F4_Actor *actor);

/* advance_scroll_and_upload_images.c */
void process_sprite_scroll_and_texture_uploads(u8 *records, s32 *image_ref, s32 operation_flags);

/* allocate_entry_slots.c */
s32 *allocate_entry_slots(s32 *entries, u32 size, s32 skip_limit);

/* get_item_name_with_fallback_pair.c */
int get_item_name_with_fallback_pair(struct DungeonItemEntry *object);

/* count_nonzero_word_prefix.c */
void *append_allocated_node_body(s32 *values, s32 lookup_key);

/* allocate_selection_menu_entry_buffers.c */
s32 allocate_selection_menu_entry_buffers(struct MenuSelectionBody *state, s32 allocation_arg);

/* assign_sprite_pack_position.c */
void assign_sprite_pack_position(struct S_80048660 *state, s32 unused_mode);

/* Data declarations. */
#include "engine/texture/gp_split_storage.h"

#endif
