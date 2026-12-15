#ifndef FRONTEND_CARD_H
#define FRONTEND_CARD_H
/* Prototypes of the functions defined in src/frontend/card/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
struct CardDevCommandPanel;
#include "frontend/card/server_menu.h"
#include "frontend/card/choice_panel.h"
#include "frontend/card/command_panel.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card/load.h"
#include "frontend/card/message_display.h"
#include "frontend/card/save_image.h"
#include "frontend/card/save_operation.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/save_menu.h"
#include "shared/entity.h"
#include "slus/display_commands.h"
#include "shared/object_node.h"

#include "frontend/card/save_slot.h"

/* CARD_DEV effect mode shared by the card and town devkit entry points. */
extern s8 card_dev_effect_mode;

struct ObjectNodeHeader;
struct CardSlotMenuState;
struct SettingsOwnerLinkedBody;
struct SpriteFrameState;
struct Menu;
struct CardDevSaveMenuBody;
struct S_8001B974_0;
struct S_8001B974_1;
struct S_8001B974_2;
struct CardDevDialogDisplay;
struct CardDevSlotDetails;
struct CardDevSlotScreenBody;
struct CardDisplayNode;
struct CardDevMenuEntry;
struct CardDevSlotEntry;
struct S_8001CD7C_0;
struct S_8001CDA0_0;
struct S_8001CDA0_1;
struct S_8001CDA0_2;
struct S_8001D668_0;
struct S_8001EC4C_0;
struct S_8001F568_0;
struct S_8001FF0C_0;
struct S_80020D0C_0;
struct S_80021394_0;
struct ObjectNodeHeader;

typedef struct MainPacket12 {
    u8 tag;
    u8 code;
    u8 pad2[2];
    s16 x;
    s16 y;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} MainPacket12;

/* The three fan lists occupy separate 0x78-byte display buffers. */
typedef struct CardBackgroundGlow {
    EllipseGlowCommands commands;
    u8 pad_24[0x78 - 0x24];
} CardBackgroundGlow;

/* The background creator clears 0x304 bytes and binds its seven display rows.
 * The first, sixth and seventh rows draw distinct packet buffers. */
typedef struct CardBackgroundBody {
    ObjectNodeHeader *owner;
    s32 *selection_flag;
    CardBackgroundGlow first_packets;
    CardBackgroundGlow alternate_packets;
    CardBackgroundGlow selected_packets;
    MainPacket12 shared_packets[4];
    u8 pad_1A0[0x78 - 0x30];
    MenuDisplayBlock primary;
    DisplayPositionWords secondary;
    s32 settings[3];
    MenuDisplayNode template_node;
    CardDevMenuEntry **entry_table;
    CardDevMenuEntry entries[7];
    MenuDisplayBlock primitives[7];
} CardBackgroundBody;

/* bind_dialog_template.c */
MenuDisplayNode *bind_dialog_template(CardMenuDisplayNode **entries);
MenuDisplayNode *forward_target(CardChoiceDisplayNode **entries);

/* build_memory_task_text.c */
void build_memory_task_text(struct CardDevSlotDetails *panel);

/* card_animate_selection_marker_rows.c */
void card_animate_selection_marker_rows(CardDevCommandPanel *panel);

/* card_background_bind_dialog_template.c */
MenuDisplayNode *card_background_bind_dialog_template(struct CardDevMenuEntry **entries);

/* card_background_bind_template.c */
MenuDisplayNode *card_background_bind_template(CardDevMenuEntry **entries);

/* card_background_build_border_packets.c */
struct CardShadedPanelPackets;
void *card_background_build_border_packets(struct CardShadedPanelPackets *packets, s32 width, s32 height);

/* card_background_build_draw_packets.c */
MainPacket12 *card_background_build_draw_packets(MainPacket12 *packet);

/* card_background_init_components.c */
void card_background_init_components(struct CardBackgroundBody *object);

/* card_background_init_entry_tables.c */
void card_background_init_entry_tables(struct CardBackgroundBody *object, s32 entry_count);

/* card_background_init_overlay_prims.c */
void *card_background_init_overlay_prims(EllipseFanCommand *fan);

/* card_background_init_prims.c */
void *card_background_init_prims(EllipseFanCommand *fan);

/* card_background_init_selected_prims.c */
void *card_background_init_selected_prims(EllipseFanCommand *fan);

/* card_background_layout_entries.c */
void card_background_layout_entries(struct CardBackgroundBody *owner);

/* card_background_set_word.c */
void card_background_set_word(struct CardBackgroundBody *object, struct ObjectNodeHeader *owner);

/* card_boot_update_slot_outputs.c */
void card_boot_update_slot_outputs(CardDevSlotMenu *panel, s32 *enabled, s32 *selected);

/* card_build_selected_slot_details.c */
void card_build_selected_slot_details(struct CardDevSlotDetails *panel);

/* card_choice_state.c */
void card_boot_set_paired_choice_selection(struct ObjectNodeHeader *object_addr, s32 value);
void card_boot_update_paired_choice_animations(struct ObjectNodeHeader *base_addr, s32 *enable_flags, s32 *active_flags);

/* card_dev_advance_boot_step.c */
s32 card_dev_advance_boot_step(void);

/* card_dev_begin_value_transition.c */
void card_dev_begin_value_transition(ObjectNodeHeader *object, s32 new_value);


/* card_dev_bind_panel_template.c */
MenuDisplayNode *card_dev_bind_panel_template(CardMenuDisplayNode **entries);

/* card_dev_bind_row_labels.c */
void card_dev_bind_row_labels(struct CardDevCommandPanel *panel);

/* card_dev_bind_slot_label.c */
void card_dev_bind_slot_label(CardDevMenu4 *panel);

/* card_dev_bind_slot_rows_template.c */
MenuDisplayNode *card_dev_bind_slot_rows_template(struct CardDevSlotEntry **entries);

/* card_dev_build_slot_path.c */
void card_dev_build_slot_path(void *target, s32 entry_index);

/* card_dev_cache_slot_summary.c */
void card_dev_cache_slot_summary(void);

/* card_dev_calc_remaining_8k_blocks.c */
s32 card_dev_calc_remaining_8k_blocks(s32 entry_count);

/* card_dev_clear_object_state.c */
void card_dev_clear_object_state(CardDevMenu10 *window);

/* card_dev_clear_op_busy.c */
s32 card_dev_clear_op_busy(void);

/* card_dev_clear_op_failed.c */
s32 card_dev_clear_op_failed(void);

/* card_dev_clear_ten_values.c */
void card_dev_clear_ten_values(CardDevMenu10 *window);

/* card_dev_close_events.c */
void card_dev_close_events(void);

/* install_pending_completion_callback.c */
void install_pending_completion_callback(CardSaveOperationBody *operation);

/* card_dev_count_cached_slots.c */
s32 card_dev_count_cached_slots(void);

/* card_dev_create_slot_screen_objects.c */
void card_dev_create_slot_screen_objects(CardChooserBody *menu);

/* card_dev_dispatch_callback_by_index.c */
void card_dev_dispatch_callback_by_index(CardSaveOperationBody *menu);

/* card_dev_drain_hw_events.c */
void card_dev_drain_hw_events(void);

/* card_dev_drain_sw_events.c */
void card_dev_drain_sw_events(void);

/* card_dev_enter_mode_default_effect.c */
void card_dev_enter_mode_default_effect(struct ObjectNodeHeader *request);

/* card_dev_enter_mode_first_effect.c */
void card_dev_enter_mode_first_effect(struct ObjectNodeHeader *request);

/* card_dev_enter_mode_second_effect.c */
void card_dev_enter_mode_second_effect(struct ObjectNodeHeader *request);

/* card_dev_event_error_handler.c */
s32 card_dev_event_error_handler(void);

/* card_dev_event_ioe_handler.c */
s32 card_dev_event_ioe_handler(void);

/* card_dev_event_new_handler.c */
s32 card_dev_event_new_handler(void);

/* card_dev_event_timeout_handler.c */
s32 card_dev_event_timeout_handler(void);

/* card_dev_flag_object_dirty.c */
void card_dev_flag_object_dirty(ObjectNodeHeader *node);

/* card_dev_flag_slot_dirty.c */
void card_dev_flag_slot_dirty(ObjectNodeHeader *slot);

/* card_dev_get_op_state.c */
s32 card_dev_get_op_state(void);

/* card_dev_get_remaining_block_summary.c */
s32 card_dev_get_remaining_block_summary(void);

/* card_dev_get_slot_marker.c */
s32 card_dev_get_slot_marker(s32 record_index);

/* card_dev_has_selected_channel.c */
s32 card_dev_has_selected_channel(void);

/* card_dev_init.c */
void card_dev_init(void);

/* card_dev_init_command_panel_frame.c */
void card_dev_init_command_panel_frame(MenuDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector);

/* card_dev_init_output_pointers.c */
void card_dev_init_output_pointers(CardDevMenu4 *panel);

/* card_dev_init_row_layout.c */
void card_dev_init_row_layout(struct CardDevCommandPanel *panel, s32 unused_row_y, s32 unused_lower_y, s32 unused_row);

/* card_dev_init_row_panel.c */
void card_dev_init_row_panel(struct CardDevCommandPanel *panel);

/* card_dev_init_row_tables.c */
void card_dev_init_row_tables(struct CardDevCommandPanel *panel);

/* card_dev_init_row_view.c */
void card_dev_init_row_view(CardDevMenuEntry *entry, MenuDisplayBlock *placement, s32 *settings, s32 row_index);

/* card_dev_init_slot_rows.c */
void card_dev_init_slot_rows(CardDevSlotMenu *panel);

/* card_dev_init_two_rows.c */
void card_dev_advance_slot_stream_pair(CardDevSlotMenu *panel);

/* card_dev_init_view_defaults.c */
void card_dev_init_view_defaults(MenuDisplayNode *state, MenuDisplayBlock *main_config, DisplayPositionWords *aux_config);

/* card_dev_layout_option_entries.c */
void card_dev_layout_option_entries(CardDevMenu10 *window);

/* card_dev_layout_selected_slot_entries.c */
void card_dev_layout_selected_slot_entries(CardDevMenu10 *window);

/* card_dev_layout_title_entries.c */
void card_dev_layout_title_entries(CardDevMenu10 *window);

/* card_dev_layout_two_rows.c */
void card_dev_layout_two_rows(CardDevSlotMenu *panel);

/* card_dev_layout_two_rows_callbacks.c */
void card_dev_layout_two_rows_callbacks(CardDevSlotMenu *owner);

/* card_dev_load_forward_object_value.c */
void card_dev_load_forward_object_value(CardDevLoadSlotScreen *screen, struct ObjectNodeHeader *request);

/* card_dev_load_set_object_value.c */
void card_dev_load_set_object_value(CardDevLoadSlotScreen *screen, struct ObjectNodeHeader *request);

/* card_dev_load_slot_metadata.c */
s32 card_dev_load_slot_metadata(s32 slot_index);

/* card_dev_load_wait_countdown.c */
void card_dev_load_wait_countdown(CardDevLoadSlotScreen *screen);


/* card_dev_no_op_save.c */
void card_dev_no_op_save(s32 unused_event);

/* card_dev_open_events.c */
void card_dev_open_events(void);

/* card_dev_print_status.c */
void card_dev_print_status(void);

/* card_dev_read_file_units_128.c */
s32 card_dev_read_file_units_128(const void *file_path, void *buffer, s32 block_count, s32 block_offset);

/* card_dev_refresh_options_object.c */
void card_dev_refresh_options_object(ObjectNodeHeader *node);

/* card_dev_refresh_save_screen.c */
void release_card_screen_parts(ObjectNodeHeader *node);

/* card_dev_clear_slot_window_words.c */
void card_dev_clear_slot_window_words(CardDevMenu10 *window);

/* card_dev_refresh_slot_outputs.c */
void card_dev_refresh_slot_outputs(ObjectNodeHeader *node, s32 *enabled, s32 *selected);

/* card_dev_reset_object_tint.c */
void card_dev_reset_object_tint(CardDevSlotWindow *object);

/* card_dev_run_init_hook.c */
void card_dev_run_init_hook(CardSaveOperationBody *menu, struct ObjectNodeHeader *request);

/* card_dev_run_temp_slot_operation.c */
void card_dev_run_temp_slot_operation(void);

/* card_dev_save_wait_countdown.c */
void card_dev_save_wait_countdown(CardSaveOperationBody *menu);

/* card_dev_select_slot_callback.c */
void card_dev_select_slot_callback(CardSaveOperationBody *task);

/* card_dev_select_sub_block.c */
void card_dev_select_sub_block(struct CardBackgroundBody *object);

/* card_dev_set_object_value.c */
void card_dev_set_object_value(CardSaveOperationBody *menu, struct ObjectNodeHeader *request);

/* card_dev_set_record_fields.c */
void card_dev_set_record_fields(CardChooserBody *menu, struct ObjectNodeHeader *request, s32 mode);

/* card_dev_set_slot_value_checked.c */
void card_dev_set_slot_value_checked(ObjectNodeHeader *node, s32 slot_value);

/* card_dev_set_word.c */
void card_dev_set_word(CardDevCommandPanel *panel, struct ObjectNodeHeader *owner);

/* card_dev_show_copy_failure_notice.c */
void card_dev_show_copy_failure_notice(struct ObjectNodeHeader *value);
/* True-address alias for the MAIN card server placement at 0x8040334C. */
void initialize_card_message_object_with_code_0x10(struct ObjectNodeHeader *value);

/* card_dev_show_copying_progress.c */
void card_dev_show_copying_progress(struct ObjectNodeHeader *target, s32 *result_slot);

/* card_dev_show_damaged_memory_card_notice.c */
void card_dev_show_damaged_memory_card_notice(struct ObjectNodeHeader *value);

/* card_dev_show_delete_confirmation.c */
void card_dev_show_delete_confirmation(struct ObjectNodeHeader *context, s32 *result_slot);

/* card_dev_show_delete_failure_notice.c */
void card_dev_show_delete_failure_notice(struct ObjectNodeHeader *target);

/* card_dev_show_format_confirmation.c */
void card_dev_show_format_confirmation(struct ObjectNodeHeader *target, s32 *answer_slot);

/* card_dev_show_format_failure_notice.c */
void card_dev_show_format_failure_notice(struct ObjectNodeHeader *input);

/* card_dev_show_format_success_notice.c */
void card_dev_show_format_success_notice(struct ObjectNodeHeader *target);
/* True-address alias for the MAIN card server placement at 0x804032AC. */
void initialize_card_message_object_with_code_0xd(struct ObjectNodeHeader *target);

/* card_dev_show_formatting_progress.c */
void card_dev_show_formatting_progress(struct ObjectNodeHeader *target, s32 *result_slot);

/* card_dev_show_insufficient_space_card_advice.c */
void card_dev_show_insufficient_space_card_advice(struct ObjectNodeHeader *value);
/* True-address alias for the MAIN card server placement at 0x80403234. */
void forward_value_initcardmessageobject_arguments(struct ObjectNodeHeader *value);

/* card_dev_show_insufficient_space_overwrite_advice.c */
void card_dev_show_insufficient_space_overwrite_advice(struct ObjectNodeHeader *target);

/* card_dev_show_load_failure_notice.c */
void card_dev_show_load_failure_notice(struct ObjectNodeHeader *target);

/* card_dev_show_loading_progress.c */
void card_dev_show_loading_progress(struct ObjectNodeHeader *context, s32 *result_slot);

/* card_dev_show_no_memory_card_notice.c */
void card_dev_show_no_memory_card_notice(struct ObjectNodeHeader *value);

/* card_dev_show_overwrite_confirmation.c */
void card_dev_show_overwrite_confirmation(struct ObjectNodeHeader *target, s32 *result_slot);

/* card_dev_show_overwrite_failure_notice.c */
void card_dev_show_overwrite_failure_notice(struct ObjectNodeHeader *value);

/* card_dev_show_overwrite_protected_notice.c */
void card_dev_show_overwrite_protected_notice(struct ObjectNodeHeader *target);
/* True-address alias for the MAIN card server placement at 0x80403374. */
void forward_target_initcardmessageobject(struct ObjectNodeHeader *target);

/* card_dev_show_please_wait_notice.c */
void card_dev_show_please_wait_notice(struct ObjectNodeHeader *target, s32 *result_slot);

/* card_dev_show_saving_progress.c */
void card_dev_show_saving_progress(struct ObjectNodeHeader *target, s32 *result_slot);

/* card_dev_start_default_screen.c */
void card_dev_start_default_screen(void);

/* card_dev_start_next_screen.c */
void card_dev_start_next_screen(CardSaveOperationBody *menu);

/* card_dev_store_save_xor_checksum.c */
void card_dev_store_save_xor_checksum(CardDevSaveWork *save);

/* card_dev_store_word.c */
void card_dev_store_word(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner);

/* card_dev_update_load_slot_highlight.c */
void card_dev_update_load_slot_highlight(CardDevLoadSlotScreen *screen);

/* card_dev_update_menu_input.c */
void card_dev_update_menu_input(CardSaveOperationBody *root);

/* card_dev_update_save_slot_selection.c */
void card_dev_update_save_slot_selection(CardSaveOperationBody *menu);

/* card_dev_update_slot_pair_rows.c */
void card_dev_update_slot_pair_rows(CardDevSlotMenu *panel);

/* card_dev_verify_save_xor_checksum.c */
s32 card_dev_verify_save_xor_checksum(CardDevSaveWork *save);

/* card_dev_wait_poll_ready.c */
s32 card_dev_wait_poll_ready(s32 poll_id);

/* card_dev_write_file_units_128.c */
s32 card_dev_write_file_units_128(const void *filename, void *buffer, s32 block_count, s32 block_offset, s32 skip_create);

/* card_dev_write_save_via_temporary_path.c */
s32 card_dev_write_save_via_temporary_path(s32 entry_id, struct CardDevSaveWork *request_id);
/* Devkit server calls to the same row at 0x80402084. */
s32 process_entry_with_table_value(s32 entry_id, s32 request_id);

/* card_devkit_set_window_saved_marker.c */
void card_devkit_set_window_saved_marker(CardDevSlotWindow *panel, s32 flag);

/* card_devkit_set_window_selection_marker.c */
void card_devkit_set_window_selection_marker(CardDevSlotWindow *panel, s32 flag);

/* card_directory_operations_g00377.c */
s32 count_entries_matching_search_path(void);
s32 card_boot_calc_remaining_8k_blocks(s32 entry_count);
s32 card_boot_has_directory_name_prefix(s32 count, const char *text);
s32 card_boot_format_card_and_wait(s32 card_slot);
void card_boot_build_slot_path(char *dest, s32 suffix_index);

/* card_info_bind_template.c */
MenuDisplayNode *card_info_bind_template(struct CardDevMenuEntry **entries);

/* card_info_set_value_and_refresh.c */
void card_info_set_value_and_refresh(struct ObjectNodeHeader *object, s32 value);

/* card_info_set_word.c */
void card_info_set_word(struct CardDevSlotDetails *panel, struct ObjectNodeHeader *owner);

/* card_save_request.c */
void card_boot_set_save_menu_request(CardSaveMenuBody *object, struct ObjectNodeHeader *request);
void card_boot_initialize_save_menu_request(CardSaveMenuBody *object, struct ObjectNodeHeader *request);

/* card_slot_menu_request.c */
void card_boot_initialize_slot_menu_request(struct CardSlotMenuState *object, struct ObjectNodeHeader *request);

/* card_slot_records.c */
void release_card_records_and_request_scene_state_three(CardSaveMenuBody *menu);
void card_boot_refresh_five_slot_objects(CardSaveMenuBody *menu);

/* card_slot_refresh.c */
void card_boot_clear_slot_selection_marker(struct ObjectNodeHeader *object);
void card_boot_refresh_slot_window(struct ObjectNodeHeader *object);

/* MAIN card server placement of card_boot_refresh_slot_window at 0x80404688. */
void card_dev_refresh_slot_window_display(struct CardDevSlotWindow *window);

/* card_sme_commit_pending_value.c */
void card_sme_commit_pending_value(CardChooserBody *menu);

/* card_sme_fade_entry.c */
void card_sme_fade_entry(CardDevMenu4 *panel);

/* card_sme_set_word.c */
void card_sme_set_word(CardDevMenu4 *panel, struct CardDevLoadNode *owner);

/* center_view_on_object.c */
void center_view_on_object(CardDevDialogDisplay *dialog);

/* clear_card_selection_flag.c */
void clear_card_selection_flag(void);

/* clear_global_if_value_zero.c */
void clear_global_if_value_zero(struct CardDevDialogDisplay *object);
void layout_last_row_item(CardDevDialogDisplay *object);

/* layout_slot_window_entries.c */
void layout_slot_window_entries(CardDevMenu10 *window);

/* fade_four_entries.c */
void fade_four_entries(CardDevDialogDisplay *dialog);

/* set_value_output_position.c */
void set_value_output_position(struct SettingsOwnerLinkedBody *body, ObjectPosition *output, struct SpriteFrameState *sprite);

/* find_text_word_bounds.c */
void find_text_word_bounds(u8 *text, s32 limit, s32 *start_out, s32 *length_out, s32 *total_out);

/* handle_object_menu_input.c */
void select_card_slot_message(CardSaveOperationBody *task);

/* init_card_background_object.c */
void * init_card_background_object(struct ObjectNodeHeader *owner, s32 *selection_flag);

/* init_card_info_object.c */
void *init_card_info_object(struct ObjectNodeHeader *owner, s32 info_value);

/* init_card_options_object.c */
ObjectNodeHeader *init_card_options_object(ObjectNodeHeader *owner);

/* init_card_slot_object.c */
ObjectNodeHeader *init_card_slot_object(ObjectNodeHeader *owner);

/* init_card_sme_object.c */
ObjectNodeHeader *init_card_sme_object(struct CardDevLoadNode *owner);

/* init_card_window_slot_object.c */
CardDevSlotWindow *init_card_window_slot_object(ObjectNodeHeader *owner, s32 slot_index);

/* init_dialog_object.c */
void init_dialog_object(struct CardDevDialogDisplay *object);

/* init_frame_primitive_pairs.c */
ColorCommand *init_frame_primitive_pairs(ColorCommand *buffer, struct CardDevDialogDisplay *dialog);

/* init_menu_entry_pointers.c */
void init_menu_entry_pointers(struct CardDevDialogDisplay *state, s32 entry_count);

/* init_menu_row_entry.c */
ColorCommand *init_menu_row_entry(CardDevDialogDisplay *context, ColorCommand *entry, s32 row_index);

/* mark_node_for_removal.c */
void mark_node_for_removal(unsigned short *data);

/* no_op_card_hook.c */
void no_op_card_hook(s32 value);

/* The selected initializer receives the whole node. Its update receives the body at +0x20. */
typedef struct CardDevLinkedValue {
    s32 *value;
    s32 index;
} CardDevLinkedValue;

typedef struct CardDevAllocatedObject {
    ObjectNodeHeader node;
    CardDevLinkedValue body;
} CardDevAllocatedObject;

CardDevAllocatedObject *create_card_object(s32 unused, s32 *init_data, s32 init_index);
void refresh_object_value(CardDevAllocatedObject *object);

/* reset_card_selection_state.c */
void reset_card_selection_state(void);

/* run_flag_handler_set_flags.c */
void create_settings_controller_and_flag_removal(void *entry);

/* save_copy_completion_g00392.c */
void initialize_save_description(struct CardSaveImage *save, s32 value);
void write_save_and_refresh_slot_windows(struct CardSlotMenuState *context);

/* save_file_updates_g00378.c */
s32 card_boot_verify_save_xor_checksum(CardSaveImage *save);
s32 card_boot_write_save_via_temporary_path(s32 slot, CardSaveImage *save);
s32 card_boot_load_save_and_clear_marker(s32 entry_index, CardSaveImage *save, s32 update_entry);

/* set_card_selection_state.c */
void set_card_selection_state(s32 select_second);

/* set_layout_params.c */
void set_layout_params(struct CardDevDialogDisplay *record, struct ObjectNodeHeader *owner, s32 value_08, s32 value_0c, s32 *result_slot);

/* toggle_card_selection_state.c */
void toggle_card_selection_state(void);

/* refresh_card_message_object.c */
s32 refresh_card_message_object(s32 flag_linked_object);

/* update_card_object_and_linked_value.c */
void update_card_object_and_linked_value(void *object_data, s32 first_value, s32 second_value);

void card_boot_open_events(void);
void card_boot_init_server(void);
void card_boot_close_events(void);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct SettingsSyncObjectBody;
void sync_settings_object_with_child(struct SettingsSyncObjectBody *object);

extern s32 D_8008DAB4_2[];
extern s32 D_80083834[];
extern s32 D_80408CDC[3];

void card_dev_initialize_option_panel(CardBackgroundBody *record, ObjectNodeHeader *owner);

extern s32 D_80408CDC[3];

extern s32 D_80083834[];
extern s32 D_8008DAB4_2[];

extern u8 card_save_screen_initial_data[0x1C];

void card_dev_init_slot_entry_tables(CardDevSlotMenu *menu, s32 entry_count);

void card_dev_initialize_slot_window(struct CardDevMenu10 *record, struct ObjectNodeHeader *owner, s32 slot_index);

struct CardSaveOperationBody;

/* card_dev_init_row_layout at 0x80403738. */
void initialize_values(struct CardDevCommandPanel *, s32, s32, s32);

/* card_dev_store_save_xor_checksum at 0x80401F98. */
void compute_store(struct CardDevSaveWork *);

/* card_dev_show_loading_progress at 0x804031E4. */
void dispatch_operation_mode_context(struct ObjectNodeHeader *, s32 *);

/* card_dev_show_overwrite_failure_notice at 0x80403144. */
void forward_value_initcardmessageobject(struct ObjectNodeHeader *);

/* Linked copy of install_pending_completion_callback. */
void func_804069FC(struct CardSaveOperationBody *);

/* card_dev_show_formatting_progress at 0x8040316C. */
void forward_target_value_initcardmessageobject_parameters(struct ObjectNodeHeader *, s32 *);

/* card_dev_show_please_wait_notice at 0x8040311C. */
void forward_target_value_initcardmessageobject(struct ObjectNodeHeader *, s32 *);

/* card_dev_begin_value_transition at 0x80403D7C. */
void save_object_value_and_set_control_fields(struct ObjectNodeHeader *, s32);

/* card_dev_show_delete_failure_notice at 0x804033C4. */
void initialize_card_message_object_with_code_0x13(struct ObjectNodeHeader *);

/* card_background_build_border_packets at 0x80404DEC. */
void *build_drawing(struct CardShadedPanelPackets *, s32, s32);

/* card_dev_build_slot_path at 0x80401BF4. */
void configure_target_for_active_state_and_entry(void *, s32);

/* card_dev_read_file_units_128 at 0x80401C70. */
s32 read_file(const void *, void *, s32, s32);

/* card_dev_write_file_units_128 at 0x80401D28. */
s32 write_byte(const void *, void *, s32, s32, s32);

#endif
