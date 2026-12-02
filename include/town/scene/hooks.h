#ifndef TOWN_SCENE_HOOKS_H
#define TOWN_SCENE_HOOKS_H
struct CatalogDisplay;
struct TownObjectSet;
/* Prototypes of the functions defined in src/town/scene/hooks/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

/* clear_script_flag_db3.c */
void clear_script_flag_db3(void);

/* forward_context_value_options.c */
void forward_context_value_options(s32 context, s32 value, s32 options);

/* forward_context_value_to_handler.c */
void forward_context_value_to_handler_d(struct TownObjectSet *first_arg, s32 second_arg);

/* forward_context_value_to_handler_a.c */
void forward_context_value_to_handler_a(struct TownObjectSet *input_a, s32 input_b);

/* forward_context_value_to_handler_b.c */
void forward_context_value_to_handler_b(struct TownObjectSet *first_value, s32 second_value);

/* forward_context_value_to_handler_c.c */
void forward_context_value_to_handler_c(struct TownObjectSet *context, s32 value);

/* forward_context_value_to_handler_e.c */
void forward_context_value_to_handler_e(struct TownObjectSet *first_input, s32 second_input);

/* forward_data_and_value.c */
s32 forward_data_and_value(struct TownObjectSet *entry, s32 entry_index);

/* forward_data_and_value_b.c */
s32 forward_data_and_value_b(struct TownObjectSet *entry, s32 entry_index);

/* forward_entry_index.c */
void forward_entry_index(struct TownObjectSet *context, s32 entry_index);

/* forward_indexed_table_value.c */
void forward_indexed_table_value(s32 index);

/* forward_pair_to_handler.c */
s32 forward_pair_to_handler(struct TownObjectSet *object, s32 entry_index);

/* forward_pair_to_handler_b.c */
s32 forward_pair_to_handler_b(struct TownObjectSet *object, s32 entry_index);

/* match_request_input_to_state.c */
s32 match_request_input_to_state(void *request_value);

/* dispatch_scene_request_with_template.c */
void dispatch_scene_request_with_template(s32 first_value, s32 unused, s32 second_value);

/* forward_request_with_local_words.c */
void dispatch_scene_request_with_local_words(struct TownObjectSet *request, s32 unused, s32 value);

/* forward_request_with_tables_d.c */
s32 dispatch_scene_alt_tables(struct TownObjectSet *request, s32 unused, s32 mode);

/* forward_scene_inputs.c */
s32 forward_scene_inputs(struct TownObjectSet *entry, s32 entry_index);

/* forward_selected_entry_to_callback.c */
void forward_selected_entry_to_callback(void);

/* forward_shared_data.c */
void forward_shared_data(void);

/* get_shared_entry_buffer.c */
s32 *get_shared_entry_buffer(void);

/* get_shared_entry_buffer_aa.c */
void *get_scene_shared_buffer_aa(void);

/* get_shared_entry_buffer_ab.c */
void *get_scene_shared_buffer_ab(void);

/* get_shared_entry_buffer_l.c */
void *get_shared_entry_buffer_l(void);

/* get_shared_entry_buffer_y.c */
void *get_shared_entry_buffer_y(void);

/* get_shared_threshold_value.c */
s32 get_shared_threshold_value(void);

/* increase_shared_byte_four_enter_state_eight.c */
void scroll_catalog_text_down(struct CatalogDisplay *controller);

/* is_pair_result_valid.c */
s32 is_pair_result_valid(s32 first_input, s32 second_input);

/* is_pair_result_valid_b.c */
s32 is_pair_result_valid_b(s32 grid_y, s32 grid_x);

/* no_op_callback.c */
void no_op_callback_d(void);

/* noop_at_ffc.c */
void noop_at_8008_ffc_0(void);

/* point_shared_buffer_at_data.c */
void func_800161DC(void);
void point_shared_buffer_at_data(void);

/* install_object_set_table.c */
void install_object_set_table(void);

/* process_goods_and_charge_price.c */
void process_goods_and_charge_price(void);

/* register_shared_data.c */
void register_shared_data(void);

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
void set_global_entry_pair(struct TownObjectSet *row, s32 entry_index);

/* set_global_entry_value_s.c */
void capture_global_entry_value(void);

/* set_script_flag_db3.c */
void set_script_flag_db3(void);

/* shared_script_no_op.c */
void shared_script_no_op(void);

void set_saved_choice_entry_flag(void);

void dispatch_scene_request_with_flag_20_template(struct TownObjectSet *request, s32 unused, s32 value);

extern u8 D_80016094[];
extern void *D_80016DC8;
extern s16 D_80017A6C;
extern s16 D_80017A74;
extern u8 D_80017EFC[];
extern void *D_80017FC0;
extern s32 D_800186B4;
extern u8 devkit_clearable_flag_bits[];

extern u8 scene_template_required_flags[];
extern u8 D_80016CDC[];
extern u8 D_80018F50[];

#endif
