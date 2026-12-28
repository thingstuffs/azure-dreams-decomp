#ifndef TOWN_SCENE_HOOKS_H
#define TOWN_SCENE_HOOKS_H
struct ObjectPosition;
struct SpriteFrameState;
struct CatalogDisplay;
struct SceneObjectSet;
/* Prototypes of the scene hooks and small callbacks. */

#include "common.h"

/* clear_script_flag_db3.c */
void clear_script_flag_db3(void);

/* forward_context_value_options.c */
void update_resident_flags_node(void *unused_body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* forward_context_value_to_handler.c */
s32 forward_context_value_to_handler_d(struct SceneObjectSet *first_arg, s32 second_arg);

/* forward_context_value_to_handler_a.c */
s32 forward_context_value_to_handler_a(struct SceneObjectSet *input_a, s32 input_b);

/* forward_context_value_to_handler_b.c */
s32 forward_context_value_to_handler_b(struct SceneObjectSet *first_value, s32 second_value);

/* forward_context_value_to_handler_c.c */
s32 forward_context_value_to_handler_c(struct SceneObjectSet *set, s32 entry_index);

/* forward_context_value_to_handler_e.c */
s32 forward_context_value_to_handler_e(struct SceneObjectSet *first_input, s32 second_input);

/* forward_data_and_value.c */
s32 forward_data_and_value(struct SceneObjectSet *set, s32 entry_index);

/* forward_data_and_value_b.c */
s32 forward_data_and_value_b(struct SceneObjectSet *set, s32 entry_index);

/* forward_entry_index.c */
s32 forward_entry_index(struct SceneObjectSet *set, s32 entry_index);

/* forward_pair_to_handler.c */
s32 forward_pair_to_handler(struct SceneObjectSet *set, s32 entry_index);

/* forward_pair_to_handler_b.c */
s32 forward_pair_to_handler_b(struct SceneObjectSet *set, s32 entry_index);

/* match_request_input_to_state.c */
s32 check_object_set_in_chosen_building(struct SceneObjectSet *set);

/* forward_request_with_local_words.c */
void *get_response_from_local_entry_pair(struct SceneObjectSet *request, s32 unused, s32 selection);

/* forward_request_with_tables_d.c */
s32 dispatch_scene_alt_tables(struct SceneObjectSet *request, s32 unused, s32 mode);

/* forward_scene_inputs.c */
s32 forward_scene_inputs(struct SceneObjectSet *set, s32 entry_index);

/* forward_selected_entry_to_callback.c */
void change_to_selected_home_map(void);

/* forward_shared_data.c */
void forward_shared_data(void);

/* get_shared_entry_buffer_aa.c */
void *get_scene_shared_buffer_aa(void);

/* get_shared_entry_buffer_ab.c */
void *get_scene_shared_buffer_ab(void);

/* get_shared_entry_buffer_l.c */
void *get_shared_entry_buffer_l(void);

/* get_shared_entry_buffer_y.c */
void *get_shared_entry_buffer_y(void);

/* get_shared_threshold_value.c */
s32 get_scene_shop_price_total(void);

/* increase_shared_byte_four_enter_state_eight.c */
void scroll_catalog_text_down(struct CatalogDisplay *controller);

/* has_carried_item.c */
s32 has_carried_item(s32 item_kind, s32 item_id);

/* no_op_callback.c */
void no_op_callback_d(void);

/* noop_at_ffc.c */
void no_op_town_player_update(void);

/* point_shared_buffer_at_data.c */
void func_800161DC(void);
void point_shared_buffer_at_data(void);

/* install_object_set_table.c */
void install_object_set_table(void);

/* process_goods_and_charge_price.c */
void process_goods_and_charge_price(void);

/* register_shared_data.c */
struct ObjectNodeHeader *register_shared_data(void);

/* request_entry_rescan.c */
void request_entry_rescan(void);

/* return_argument.c */
s32 return_argument(s32 value);

/* return_argument_b.c */
s32 return_argument_b(s32 value);

/* return_zero_fn.c */
s32 return_zero_fn(void);

/* return_zero_fn_p.c */
s32 return_zero_fn_p(void);

/* send_shared_town_record.c */
void send_shared_town_record(void);

/* set_global_entry_pair.c */
void set_global_entry_pair(struct SceneObjectSet *row, s32 entry_index);

/* set_global_entry_value_s.c */
void install_scene_capture_object_sets(void);

/* set_script_flag_db3.c */
void set_script_flag_db3(void);

/* shared_script_no_op.c */
void shared_script_no_op(void);

void set_saved_choice_entry_flag(void);

void *get_response_from_local_rows_and_flags(struct SceneObjectSet *request, s32 unused, s32 selection);

struct InputRecord;

extern s16 scene_template_required_flags[];
extern u8 scene_shared_buffer_l[];

#endif
