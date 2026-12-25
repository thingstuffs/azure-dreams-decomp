#ifndef TOWN_DEVKIT_H
#define TOWN_DEVKIT_H
/* Prototypes of the functions defined in src/town/devkit/. */

#include "common.h"
#include "town/scene/list_setup.h"
#include "town/devkit/page_trace_methods_data.h"

extern DevkitCachedServiceTable *devkit_callback_owner[4];
extern DevkitServiceTable *devkit_kind_callback_owner[4];

/* The state behind devkit_flag_state owns the bitmap and the adjacent input and stage
 * flags. Input handlers update bit 30 at +0x30, page handlers set bits at +0x34. */
typedef struct DevkitFlagState {
    s32 words[12];
    s32 input_flags;
    u32 stage_flags;
} DevkitFlagState;

extern DevkitFlagState *devkit_flag_state;

struct ObjectNodeHeader;
typedef struct OvWork {
    s32 unk_00;
    s32 *flag_words; /* the bitmap of the indexed flags */
    s32 kind;
    TownSceneListOwner *list_owner;
    u32 packed_index_offset; /* shift_index_and_add_offset_b adds it */
    s32 *row_key_lookup; /* the final key of each row key index */
    void *services; /* +0x18, the trace slots differ between images */
    u8 pad_1C[0x18];
} OvWork;

/* The uncached flag handlers read the status byte through the pointer at
 * 0xA0700F40 and the stage counter through the pointer at 0xA0700F5C. */
typedef struct DevkitPageState {
    u8 flag_bits[0xE];
    u8 status;
} DevkitPageState;

/* The selection image copies thirteen words. Its first word points at
 * the bitmap and status block, whereas the adjustment routines use
 * an integer base in the first word of their own OvWork. */
typedef struct DevkitSelectionWork {
    void *state;
    s32 unk_04;
    s32 kind;
    u8 pad_0C[0xC];
    DevkitServiceTable *services;
    struct ValueHolder *stage_counter; /* +0x1C: counts the finished stages */
    u8 pad_20[0x14];
} DevkitSelectionWork;

/* The uncached devkit images place their work copies at different
 * offsets from this page. The stage image uses the earlier copy and
 * the selection image uses the later one. The table spans stop at
 * the next known field, regardless of how many entries are active. */
typedef struct DevkitOverlayPage {
    /* 0x000 */ u8 prefix[0x9D4];
    /* 0x9D4 */ s32 setup_result;
    /* 0x9D8 */ s32 setup_argument;
    /* 0x9DC */ u16 flag_pairs[7][2]; /* pairs 1 through 6 are dispatched */
    /* 0x9F8 */ u8 pad_9F8[0x10];
    /* 0xA08 */ s32 table_words[0x4C]; /* the grid reads every other word */
    /* 0xB38 */ u8 pad_B38[8];
    /* 0xB40 */ s32 stage_kind;
    /* 0xB44 */ u8 pad_B44[0xC];
    /* 0xB50 */ DevkitServiceTable *stage_trace;
    /* 0xB54 */ u8 pad_B54[0x3C8];
    /* 0xF1C */ s16 source_ids[4];
    /* 0xF24 */ s16 target_ids[4];
    /* 0xF2C */ s16 clearable_flag_bits[4];
    /* 0xF34 */ s16 leading_flag_ids[4];
    /* 0xF3C */ s32 saved_selection;
    /* 0xF40 */ DevkitSelectionWork selection_work;
} DevkitOverlayPage;

extern DevkitOverlayPage devkit_overlay_page;
struct CardDevSlotDetails;

/* Pages 0 to 3 of the flag page tool, called by its scripts; one file each. */
s32 run_devkit_page_0_flag_scan(void);
void run_devkit_page_1_failure_callback(void);
s32 run_devkit_page_2_failed_test_callback(void);
s32 run_devkit_page_3_flag_scan(void);
s32 call_page_1_callback_at_first_clear_flag(void);
s32 call_page_2_callback_at_first_clear_flag(void);

/* set_indexed_flag.c, clear_indexed_flag.c, test_indexed_flag.c */
void set_indexed_flag(s32 bit_index);
void clear_indexed_flag(s32 bit_index);
s32 test_indexed_flag(s32 flag_index);

/* advance_devkit_entry_step_152.c */
s32 advance_devkit_entry_step_152(s32 index);

/* advance_devkit_entry_step_278.c */
s32 advance_devkit_entry_step_278(s32 index);

/* handle_devkit_page_2_clear.c */
s32 handle_devkit_page_2_clear(s32 value);

/* propagate_devkit_page_flag_pair.c */
void propagate_devkit_page_flag_pair(s32 index);

/* read_flag_row_report_2.c */
s32 read_flag_row_report_2(void);


/* set_stage_flag_four_if_ready.c */
s32 set_stage_flag_four_if_ready(s32 entry_index);

/* call_helper_fixed_id.c */
s32 call_helper_with_fixed_id_1(void);

/* call_helper_fixed_id_b.c */
s32 call_helper_with_fixed_id_2(void);

/* call_helper_fixed_id_c.c */
s32 call_helper_with_fixed_id_3(void);

/* call_helper_fixed_id_d.c */
s32 call_helper_with_fixed_id_4(void);

/* call_helper_fixed_id_e.c */
s32 call_helper_with_fixed_id_5(void);

/* call_helper_fixed_id_f.c */
s32 call_helper_with_fixed_id_6(void);

/* check_devkit_secondary_condition.c */
s32 check_devkit_secondary_condition(s32 value_index);

/* clear_stored_id_bits.c */
void clear_stored_id_bits(void);


/* copy_overlay_work_record_trace.c */
void copy_overlay_work_record_trace(struct OvWork *p);

/* copy_scene_buffer_data.c */
void copy_scene_buffer_data(OvWork *source);


/* copy_trace_overlay_work_record.c */
void copy_and_trace_overlay_work_record(struct OvWork *p);

/* dev_copy_overlay_work_and_trace.c */
void dev_copy_overlay_work_and_trace_47(OvWork *p);


/* dev_dispatch_flag_test_and_get_result_alt.c */
s32 dev_dispatch_flag_test_and_get_result_alt(void);

/* get_selected_flag_state.c */
s32 get_selected_flag_state(s32 unused_selection);

/* update_combined_flag.c */
void update_combined_flag(void);

/* print_scene_sequence_number_sno.c */
void print_scene_sequence_number_sno(s32 kind);

/* dev_report_kind_mode_sno.c */
void dev_report_kind_mode_sno(s32 kind);


/* dispatch_by_leading_id_flags.c */
s32 dispatch_by_leading_id_flags(void);

/* dispatch_devkit_callback_by_run_length.c */
s32 dispatch_devkit_callback_by_run_length(void);

/* dispatch_first_rejected_entry.c */
s32 dispatch_first_rejected_entry(void);

/* entry_pass_indexed_table.c */
s32 set_stage_flag_one_if_ready(s32 fallback_result);


/* find_devkit_callback_value_index.c */
s32 find_devkit_callback_value_index(void);

/* finish_stage_for_index.c */
s32 finish_stage_for_index(s32 index);

/* clear_six_flag_pairs.c */
void clear_six_flag_pairs(void);


/* grid_resolve_indexed_records.c */
void grid_resolve_indexed_records(s32 list_index);

/* set_flag_152_if_entry_bit_0.c */
void set_flag_152_if_entry_bit_0(s32 row, s32 column);


/* run_indexed_operation_and_get_value.c */
s32 run_indexed_operation_and_get_value(s32 table_index, s32 call_input, s32 call_param, s32 call_extra);

/* run_indexed_operation_plus_base.c */
s32 run_indexed_operation_plus_base(s32 table_index, s32 call_input, s32 call_param);

/* handle_devkit_page_value.c */
s32 handle_devkit_page_2_value(s32 carry_value);

/* invoke_runtime_callback.c */
s32 invoke_runtime_callback(void);

/* invoke_indexed_runtime_operation.c */
void invoke_indexed_runtime_operation(s32 scene_index);

/* load_scene_data_block.c */
void load_scene_data_block(s32 scene, s32 mode);

/* init_card_dev_slot_screen_object.c */
void *init_card_dev_slot_screen_object(struct ObjectNodeHeader *request, s32 mode);

/* set_devkit_flag_for_index.c */
void set_devkit_flag_for_index(s32 index);

/* clear_devkit_flag_for_index.c */
void clear_devkit_flag_for_index(s32 index);

/* set_stage_flag_two_if_ready.c */
s32 set_stage_flag_two_if_ready(s32 fallback_result);

/* reinit_card_and_write_sector.c */
void reinit_card_and_write_sector(s32 sector);

/* start_card_dev_slot_screen_mode_one.c */
void start_card_dev_slot_screen_mode_one(struct ObjectNodeHeader *request);

/* start_card_dev_slot_screen_mode_zero.c */
void start_card_dev_slot_screen_mode_zero(struct ObjectNodeHeader *request);

/* clear_table_flag_pair.c */
void clear_table_flag_pair(void);

/* read_selected_table_value.c */
s32 read_selected_table_value(void);

/* redraw_busy_entry_list.c */
void redraw_busy_entry_list(s32 unused_list_length, s32 unused_row_value);


/* dispatch_scene_stage_at_count_two.c */
s32 dispatch_scene_stage_at_count_two(s32 entry);

/* dispatch_scene_stage_if_counter_positive.c */
s32 dispatch_scene_stage_if_counter_positive(s32 fallback_result);

/* dispatch_scene_stage_at_count_three.c */
s32 dispatch_scene_stage_at_count_three(s32 entry);

/* mark_card_dev_object_handles_dirty.c */
void mark_card_dev_object_handles_dirty(struct ObjectNodeHeader *node);

/* set_flag_107_if_entry_bit_0.c */
void set_flag_107_if_entry_bit_0(s32 group, s32 slot);

/* advance_devkit_entry_step_107.c */
s32 advance_devkit_entry_step_107(s32 id);

/* setup_data_and_resolve_record_indices.c */
void setup_data_and_resolve_record_indices(s32 unused_list_length, s32 unused_record_value);

/* reset_cursor_and_redraw_list.c */
s32 reset_cursor_and_redraw_list(void);

/* rounded_bit_index.c */
void clear_six_devkit_bitmap_bits(void);

/* stop_card_services.c */
void stop_card_services(void);

/* init_card_services.c */
void init_card_services(void *context);

/* start_card_services.c */
void start_card_services(void);


/* scale_stored_value_and_base.c */
void scale_stored_value_and_base(void);


/* select_memory_task_exit.c */

/* set_devkit_value_to_nine.c */
void set_devkit_value_to_nine(void);

/* set_global_object_field_f.c */
#include "town/devkit/mode.h"

/* set_overlay_kind_from_callback.c */
void set_overlay_kind_from_callback(void);

/* set_slot_bit_when_allowed.c */
s32 set_slot_bit_when_allowed(s32 slot);


/* shop_advance_entry_step.c */
s32 advance_selected_flag_row(s32 index);

/* propagate_indexed_flag_pair.c */
void propagate_indexed_flag_pair(s32 entry_index);

/* advance_clear_flag_row.c */
s32 advance_clear_flag_row(void);

/* get_first_script_for_mode.c */
s32 get_first_script_for_mode(void);

/* shop_get_entry_value_or_fallback.c */
s32 read_flag_row_fallback(void);

/* shop_get_global_value.c */
s32 read_stored_runtime_word(void);

/* get_second_script_for_mode.c */
s32 get_second_script_for_mode(void);

/* get_third_script_for_mode.c */
s32 get_third_script_for_mode(void);

/* shop_process_entry_pairs.c */
void clear_three_flag_pairs(void);

/* shop_read_selected_row_value.c */
s32 read_flag_row_report(void);

/* shop_run_open_sequence.c */
s32 initialize_flag_selection(void);

/* test_flag_list_terminator.c */
s32 test_flag_list_terminator(s32 list_index);

/* store_callback_result_for_key.c */
void store_callback_result_for_key(void);

/* store_state_byte_and_return.c */
s32 store_state_byte_and_return(s32 value);

/* trace_work_record_kinds.c */
void trace_work_record_kinds(struct OvWork *p);

/* set_flag_278_if_entry_bit_0.c */
void set_flag_278_if_entry_bit_0(s32 row, s32 column);

/* update_flag_page_2_value.c */
s32 update_flag_page_2_value(s32 carry_value);

/* update_flagged_selection_index.c */
s32 update_flagged_selection_index(s32 initial_index);

/* update_selection_mask_and_status.c */
s32 update_selection_mask_and_status(s32 index);

/* Address-qualified entries of distinct diagnostic devkit builds. */
s32 check_devkit_secondary_condition_8070021c(s32 value_index);

extern DevkitPageState *devkit_state_block_pointer;
extern u8 devkit_block_assert_format[];
extern u8 devkit_block_assert_filename[];
extern s32 devkit_scene_resource_entry[];
extern s32 devkit_stored_runtime_word;
extern s32 devkit_special_value;
/* The first slot is the list owner in the copied work record at +0x0C. */
extern TownSceneListRow devkit_block_override_scene_rows[];
extern TownSceneListRow *devkit_block_scene_row_tables[];
extern s32 devkit_block_list_busy_flag;
extern OvWork devkit_scene_overlay_work;
extern OvWork devkit_scene_copy_buffer; /* the copy another build of the scene image keeps */
extern s32 devkit_indexed_operation_offsets[];
extern s16 devkit_leading_flag_ids[];

typedef struct ValueHolder {
    u8 pad[8];
    s32 *value;
} ValueHolder;

extern ValueHolder *devkit_stage_value_owner[3];

extern s16 devkit_page_target_flags[];
extern s16 devkit_saved_selection_flag_id;
extern s32 devkit_saved_selection_index;


#endif
