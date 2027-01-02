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
    s32 flag_words[12];
    s32 input_flags;
    u32 stage_flags;
} DevkitFlagState;

extern DevkitFlagState *devkit_flag_state;

struct ObjectNodeHeader;
typedef struct OvWork {
    s32 image_base;
    s32 *flag_words; /* the bitmap of the indexed flags */
    s32 kind;
    TownSceneListOwner *list_owner;
    u32 packed_index_offset; /* scale_index_and_add_offset adds it to the scene resource number times 8 */
    s32 *row_key_lookup; /* the final key of each row key index */
    void *services; /* +0x18, the trace slots differ between images */
    u8 pad_1C[0x18];
} OvWork;

/* The uncached flag handlers read the status byte through the pointer at
 * 0xA0700F40 and the stage counter through the pointer at 0xA0700F5C. In the flag page image other routines take the
 * word at 0xA0700F40 as the load address (devkit_flag_page_work): one word with two uses. The entry routine of the image
 * stores the first word of its packet there. */
typedef struct DevkitPageState {
    u8 flag_bits[0xE];
    u8 status;
} DevkitPageState;

/* The selection image copies thirteen words. Its first word points at
 * the bitmap and status block, whereas the adjustment routines use
 * an integer base in the first word of their own OvWork. In the flag page image it is the same word for both. */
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
    /* 0x9DC */ u16 flag_pairs[7][2];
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

/* set_stage_bit_five_and_dispatch_page_two.c */
s32 set_stage_bit_five_and_dispatch_page_two(s32 fallback_result);

/* propagate_devkit_page_flag_pair.c */
void propagate_devkit_page_flag_pair(s32 index);

/* read_flag_row_report_2.c */
s32 read_flag_row_report_2(void);

/* set_stage_flag_four_if_ready.c */
s32 set_stage_flag_four_if_ready(s32 entry_index);

/* call_helper_with_fixed_id_1.c */
s32 call_helper_with_fixed_id_1(void);

/* call_helper_with_fixed_id_2.c */
s32 call_helper_with_fixed_id_2(void);

/* call_helper_with_fixed_id_3.c */
s32 call_helper_with_fixed_id_3(void);

/* call_helper_with_fixed_id_4.c */
s32 call_helper_with_fixed_id_4(void);

/* call_helper_with_fixed_id_5.c */
s32 call_helper_with_fixed_id_5(void);

/* call_helper_with_fixed_id_6.c */
s32 call_helper_with_fixed_id_6(void);

/* test_page_flag_with_targets_clear.c */
s32 test_page_flag_with_targets_clear(s32 value_index);

/* clear_stored_id_bits.c */
void clear_stored_id_bits(void);

/* copy_overlay_work_record_trace.c */
void copy_overlay_work_record_trace(struct OvWork *source);

/* copy_scene_buffer_data.c */
void copy_scene_buffer_data(OvWork *source);

/* copy_and_trace_overlay_work_record.c */
void copy_and_trace_overlay_work_record(struct OvWork *source);

/* dev_copy_overlay_work_and_trace_47.c */
void dev_copy_overlay_work_and_trace_47(OvWork *source);

/* dev_dispatch_flag_test_and_get_result_alt.c */
s32 dev_dispatch_flag_test_and_get_result_alt(void);

/* get_devkit_guard_flag_pair_state.c */
s32 get_devkit_guard_flag_pair_state(s32 unused_selection);

/* update_combined_flag.c */
void update_combined_flag(void);

/* print_selection_trace.c */
void print_selection_trace(s32 kind);

/* dev_report_kind_mode_sno.c */
void dev_report_kind_mode_sno(s32 kind);

/* dispatch_by_leading_id_flags.c */
s32 dispatch_by_leading_id_flags(void);

/* dispatch_devkit_callback_by_run_length.c */
s32 dispatch_devkit_callback_by_run_length(void);

/* dispatch_first_clear_flag_row.c */
s32 dispatch_first_clear_flag_row(void);

/* set_stage_flag_one_if_ready.c */
s32 set_stage_flag_one_if_ready(s32 fallback_result);

/* find_devkit_callback_value_index.c */
s32 find_devkit_callback_value_index(void);

/* finish_stage_for_index.c */
s32 finish_stage_for_index(s32 index);

/* clear_six_flag_pairs.c */
void clear_six_flag_pairs(void);

/* bind_scene_rows_by_index_and_remap_ids.c */
void bind_scene_rows_by_index_and_remap_ids(s32 list_index, s32 unused_setup_argument);

/* set_flag_152_if_entry_bit_0.c */
void set_flag_152_if_entry_bit_0(s32 row, s32 column);

/* propagate_flag_pair_and_get_dispatch_value.c */
s32 propagate_flag_pair_and_get_dispatch_value(s32 table_index);

/* propagate_flag_pair_and_get_overlay_address.c */
s32 propagate_flag_pair_and_get_overlay_address(s32 table_index);

/* set_stage_bit_four_and_dispatch_page_two.c */
s32 set_stage_bit_four_and_dispatch_page_two(s32 fallback_result);

/* invoke_runtime_callback.c */
struct ObjectNodeHeader *invoke_runtime_callback(void);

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

/* start_card_dev_slot_screen_mode_one.c */
void start_card_dev_slot_screen_mode_one(struct ObjectNodeHeader *request);

/* start_card_dev_slot_screen_mode_zero.c */
void start_card_dev_slot_screen_mode_zero(struct ObjectNodeHeader *request);

/* clear_table_flag_pair.c */
void clear_table_flag_pair(void);

/* propagate_flag_pair_and_get_cursor_value.c */
s32 propagate_flag_pair_and_get_cursor_value(void);

/* mark_devkit_list_busy_and_remap_callbacks.c */
void mark_devkit_list_busy_and_remap_callbacks(s32 unused_cursor_index, s32 unused_row_value);

/* dispatch_page_one_from_stage_two.c */
s32 dispatch_page_one_from_stage_two(s32 fallback_result);

/* dispatch_scene_stage_if_counter_positive.c */
s32 dispatch_scene_stage_if_counter_positive(s32 fallback_result);

/* dispatch_page_one_from_stage_three.c */
s32 dispatch_page_one_from_stage_three(s32 fallback_result);

/* card_dev_remove_chooser_and_children.c */
void card_dev_remove_chooser_and_children(struct ObjectNodeHeader *node);

/* set_flag_107_if_entry_bit_0.c */
void set_flag_107_if_entry_bit_0(s32 group, s32 slot);

/* advance_devkit_entry_step_107.c */
s32 advance_devkit_entry_step_107(s32 index);

/* bind_setup_scene_rows_and_remap_ids.c */
void bind_setup_scene_rows_and_remap_ids(s32 unused_cursor_index, s32 unused_record_value);

/* reset_devkit_cursor_and_prepare_list.c */
s32 reset_devkit_cursor_and_prepare_list(void);

/* clear_six_devkit_bitmap_bits.c */
void clear_six_devkit_bitmap_bits(void);

/* scale_index_and_add_offset.c */
void scale_index_and_add_offset(void);

/* set_devkit_value_to_nine.c */
void set_devkit_value_to_nine(void);

#include "town/devkit/mode.h"

/* set_overlay_kind_from_callback.c */
void set_overlay_kind_from_callback(void);

/* set_slot_bit_when_allowed.c */
s32 set_slot_bit_when_allowed(s32 slot);

/* advance_selected_flag_row.c */
s32 advance_selected_flag_row(s32 index);

/* propagate_indexed_flag_pair.c */
void propagate_indexed_flag_pair(s32 entry_index);

/* advance_clear_flag_row.c */
s32 advance_clear_flag_row(void);

/* get_first_script_for_mode.c */
s32 get_first_script_for_mode(void);

/* read_flag_row_fallback.c */
s32 read_flag_row_fallback(void);

/* read_stored_runtime_word.c */
s32 read_stored_runtime_word(void);

/* get_second_script_for_mode.c */
s32 get_second_script_for_mode(void);

/* get_third_script_for_mode.c */
s32 get_third_script_for_mode(void);

/* clear_three_flag_pairs.c */
void clear_three_flag_pairs(void);

/* get_shop_row_entry_three_value_and_report.c */
s32 get_shop_row_entry_three_value_and_report(void);

/* select_flag_row_and_load_scene_data.c */
s32 select_flag_row_and_load_scene_data(void);

/* test_flag_list_terminator.c */
s32 test_flag_list_terminator(s32 row_index);

/* store_callback_result_for_key.c */
void store_callback_result_for_key(void);

/* store_state_byte_and_return.c */
s32 store_state_byte_and_return(s32 value);

/* trace_work_record_kinds.c */
void trace_work_record_kinds(struct OvWork *source);

/* set_flag_278_if_entry_bit_0.c */
void set_flag_278_if_entry_bit_0(s32 row, s32 column);

/* dispatch_page_two_if_test_passes.c */
s32 dispatch_page_two_if_test_passes(s32 fallback_result);

/* update_flagged_selection_index.c */
s32 update_flagged_selection_index(s32 initial_index);

/* update_selection_mask_and_status.c */
s32 update_selection_mask_and_status(s32 index);

extern DevkitPageState *devkit_state_block_pointer;
/* The work copy of the flag page image, at 0xA0700F40. Its first word is also devkit_state_block_pointer: the setters of
 * the script variables add it as the load address, the flag routines follow it as a pointer to flag bytes. */
extern OvWork devkit_flag_page_work;
extern u8 devkit_block_assert_format[];
extern u8 devkit_block_assert_filename[];
extern s32 devkit_scene_resource_entry[];
extern s32 devkit_stored_runtime_word;
extern s32 devkit_special_value;
/* The rows that load_scene_data_block gives the list owner of devkit_scene_overlay_work in mode 2. */
extern TownSpawnEntry devkit_block_override_scene_rows[];
extern TownSpawnEntry *devkit_block_scene_row_tables[];
extern s32 devkit_block_list_busy_flag;
extern OvWork devkit_scene_overlay_work;
extern OvWork devkit_scene_copy_buffer; /* the copy another build of the scene image keeps */
extern s32 devkit_indexed_operation_offsets[];
extern s16 devkit_leading_flag_ids[];

typedef struct ValueHolder {
    u8 pad[8];
    s32 *finished_stages;
} ValueHolder;

extern ValueHolder *devkit_stage_value_owner[3];

extern s16 devkit_page_target_flags[];
extern s16 devkit_saved_selection_flag_id;
extern s32 devkit_saved_selection_index;

/* Flag indices select bits in devkit_scene_overlay_work.flag_words or fixed test results. */
enum DevkitIndexedFlag {
    DEVKIT_ALWAYS_CLEAR = 0, /* Report a clear flag unconditionally and ignore requests to set it */
    DEVKIT_ALWAYS_SET = 1, /* Report a set flag unconditionally and ignore requests to clear it */
    DEVKIT_GATED_STEP = 0x107, /* Advance a ready row after the group slot arms the gated step */
    DEVKIT_GRID_STEP = 0x152, /* Advance the row armed by a grid cell once its guard clears */
    DEVKIT_SHOP_STEP = 0x1F9, /* Allow the selected shop row to advance when its list is complete */
    /* Record the special value or offset request and prevent the combined flag from being set */
    DEVKIT_SPECIAL_VALUE_READ = 0x20C,
    DEVKIT_COMBINED_READY = 0x24C, /* Set the combined flag only when both blocking flags are clear */
    /* Prevent the combined flag from being set even when the special value flag is clear */
    DEVKIT_COMBINED_BLOCKER = 0x268,
    DEVKIT_STEP_ARMED = 0x278, /* An entry with its low bit set arms the next step until a row advances or restarts */
    DEVKIT_RESTART_COMPANION = 0x280, /* Clear this flag along with the restart request when resetting rows */
    /* Clear the completion flags for rows two through four and resume at the first clear row */
    DEVKIT_RESTART_ROWS = 0x281,
    DEVKIT_COMPLETE_ROW = 0x288, /* Allow the ready row to be marked complete before dispatch continues */
};

#endif
