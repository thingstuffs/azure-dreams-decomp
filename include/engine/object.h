#ifndef ENGINE_OBJECT_H
#define ENGINE_OBJECT_H
/* Prototypes of the functions defined in src/engine/object/. */

#include "engine/window/params.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/window/model.h"

struct ScriptController;
struct TownObjectRecord;
struct WindowObjectBody;
struct InputRecord;
struct RuntimeLinkedNode;

/* change_map.c */
void change_map(struct InputRecord *map_request);

/* clear_resident_bitmap_bit.c */
void clear_resident_bitmap_bit(s32 flag_id);

/* dispatch_town_transition.c */
void dispatch_town_transition(void);

/* entry_runtime_clear_value.c */
void clear_object_pool_in_use_flags(void);

/* entry_runtime_is_record_handler_changed.c */
s32 is_script_or_map_change_pending(struct ScriptController *controller);

/* entry_runtime_set_record_value_and_buffer.c */
void reset_script_message_window(struct ScriptController *controller, u8 *script, s32 requested_selector);

/* entry_runtime_store_value_in_shifted_slot_pool.c */
s32 queue_pool_service_script(u8 *script);

/* entry_set_resident_bitmap_bit.c */
void set_resident_bits_for_matching_key(s16 key);

/* entry_test_resident_bitmap_bit.c */
u8 *get_speaker_name(s32 person_id);

/* initialize_attached_render_node.c */
void initialize_attached_message_window_node(struct ObjectNodeHeader *node_storage, WindowModel *attached_object, struct WindowObjectBody *parent, s16 object_id, struct ScriptController *owner);

/* obj_cancel_sw_set.c */
#include "slus/gp_shared_8099c.h"
struct WindowRenderPrefix;
s32 draw_linked_sprite_nodes(struct WindowDrawDescriptor *first_node, ObjectPosition *first_transform, SpriteFrameState *sprite);

/* clear_script_pending_values.c */
void clear_script_pending_values(void);

/* clear_word.c */
void clear_word(s32 *value);

/* find_free_pool_record.c */
struct WindowModel *find_free_pool_record(void);

/* init_unit_scale_record.c */
void init_unit_scale_record(WindowModel *model, WindowModel *parent);

/* is_node_registered.c */
s32 is_node_registered(struct TownObjectRecord *object);

/* has_active_script_handler.c */
s32 has_active_script_handler(struct ScriptController *controller);

/* entry_runtime_prepend_doubly_linked_node.c: links the self-reference at body +0x54. */
struct WindowNodeHead;
void prepend_embedded_object_node(struct ScriptController *controller, struct WindowNodeHead *window);

/* prepend_owner_list_node.c */
void prepend_owner_list_node(struct ScriptController *controller, struct RuntimeLinkedNode *node);

/* draw_sprites_with_dimmed_copies.c */
s32 draw_sprites_with_dimmed_copies(u8 *node_data, ObjectPosition *position, SpriteFrameState *current_sprite);

/* runtime_set_record_byte_three.c */
void runtime_set_record_byte_three(struct ScriptController *controller, s32 text_speed);

/* set_script_text_pointer.c */
void set_script_text_pointer(struct ScriptController *controller, u8 *script);

/* push_script_slot_value.c */
void push_script_slot_value(s32 script_address);

/* unlink_owner_list_node.c */
void unlink_owner_list_node(struct RuntimeLinkedNode *node);

/* set_resident_bitmap_bit.c */
void set_resident_bitmap_bit(s32 bit_id);

/* test_resident_bitmap_bit.c */
s32 test_resident_bitmap_bit(s16 bit_id);

/* Data declarations. */
extern WindowPoint attached_window_default_page;
extern WindowSize attached_window_default_texture_size;

#endif
