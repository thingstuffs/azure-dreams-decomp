#ifndef FRONTEND_LIBCARD_H
#define FRONTEND_LIBCARD_H
#include "frontend/libcard/slot_list.h"
struct CardSaveImage;
#include "frontend/libcard/save_menu.h"
#include "frontend/libcard/message_dialog.h"
struct ObjectNodeHeader;
struct CardFileListPanel;
struct CardSaveHeadingDisplayPrefix;
struct CardHeadingDrawState;
/* Prototypes of the functions defined in src/frontend/libcard/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/format_operation.h"
#include "shared/object_node.h"

/* Resident message records: five string pointers followed by four layout bytes.
 * Retail consumers use a 24-byte stride; the full array bound is not established. */
typedef struct CardMenuEntry {
    u8 *words[5];
    u8 choice_count;
    u8 default_choice;
    u8 max_chars;
    u8 line_count;
} CardMenuEntry;

extern CardMenuEntry card_menu_entry_values[];
/* Three command labels are read; the complete array bound is unestablished. */
extern u8 *card_command_panel_label_messages[];
/* Metadata +0xC byte view; slots are selected with a 0x80-byte stride. */
extern u8 card_slot_payload[];
/* Byte index sequences stop at their node limit; complete bounds are unestablished. */
extern u8 card_choice_chain_indices[];
extern u8 card_panel_chain_indices[];

struct FrameNode;
extern struct FrameNode card_choice_cursor_data;

typedef struct Node8002BB08 {
    ObjectNodeHeader header;
    s32 mode;
    s32 unk24;
    u8 pad28[0x18];
    s32 unk40;
    s32 unk44;
} CardChooser;

void card_boot_destroy_card_chooser(CardChooser *entry);
#include "records/Rec_func_8002290C_arg0.h"
/* Slot-menu payload: the request returns to its owning card chooser. */
#include "frontend/libcard/slot_menu.h"

/* Selection fields shared by the slot-detail dispatcher and its updater. */
#include "frontend/libcard/slot_details.h"
#include "frontend/card/save_image.h"

void card_boot_refresh_slot_details(struct CardFileListPanel *object);

struct Node8002BB08;
struct Object_800128C8;
typedef struct Object_800128C8 {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ void *slot_details;
    /* 0x08 */ u8 pad08[0x0C];
    /* 0x14 */ void *request; /* chooser request pointer */
    /* 0x18 */ CardChooserPresence card_presence;
    /* 0x20 */ void *backdrop;
    /* 0x24 */ s32 unk_24;
    /* 0x28 */ s32 state; /* save-menu state view */
    /* 0x2C */ s32 unk_2C;
    /* 0x30 */ s32 unk_30;
    /* 0x34 */ s32 unk_34;
    /* 0x38 */ s32 wait_notice_state;
    /* 0x3C */ s32 countdown; /* save-menu countdown view */
    /* 0x40 */ s32 unk_40;
    /* 0x44 */ s32 callback_index;
} Object_800128C8;
struct CardMessageDialogBody;
struct CardChoiceOwner;
struct S_800491F4;
struct CardDisplayNode;

/* advance_card_boot_stream_pair.c */
void advance_card_boot_stream_pair(struct CardChoiceOwner *state);

/* set_file_list_selection.c */
void set_file_list_selection(ObjectNodeHeader **dest, ObjectNodeHeader *parent);

/* assign_object_descriptor_check.c */
void start_settings_after_transition(void *object_data_addr);

/* configure_card_file_list_windows.c */
void configure_card_file_list_windows(struct CardFileListPanel *window_state);

/* card_boot_handle_slot_selection_input.c */
void card_boot_handle_slot_selection_input(CardSlotMenuState *object);

/* card_boot_animate_command_panel_selection.c */
s32 card_boot_animate_command_panel_selection(CardCommandPanelBody *state);

/* card_boot_apply_slot_deletion_response.c */
void card_boot_apply_slot_deletion_response(CardSlotMenuState *object);

/* card_boot_begin_selected_value_transition.c */
void card_boot_begin_selected_value_transition(ObjectNodeHeader *panel, s32 value);

/* card_boot_bind_command_panel_resources.c */
void card_boot_bind_command_panel_resources(CardCommandPanelBody *panel);

/* card_boot_bind_save_heading.c */
void card_boot_bind_save_heading(struct CardSaveHeadingDisplayPrefix *record);

/* card_boot_build_resident_bit_mask.c */
s32 card_boot_build_resident_bit_mask(void);

/* card_boot_prepare_save_buffer.c */
void card_boot_prepare_save_buffer(struct CardSaveImage *save, s32 config, s32 mode);

/* card_boot_build_save_description.c */
void card_boot_build_save_description(struct CardSaveImage *save, s32 index);

/* card_boot_build_shaded_panel_packets.c */
struct CardShadedPanelPackets;
void *card_boot_build_shaded_panel_packets(struct CardShadedPanelPackets *packets, u32 x, u32 y);

/* card_boot_clear_ten_display_slots.c */
struct CardSlotWindow;
void card_boot_clear_ten_display_slots(struct CardSlotWindow *object);

/* card_boot_close_events_and_resume_timer.c */
void card_boot_close_events_and_resume_timer(void);

/* card_boot_confirm_selected_slot_deletion.c */
void card_boot_confirm_selected_slot_deletion(struct CardSlotMenuState *menu);

/* card_boot_create_menu_child_panels.c */
void card_boot_create_menu_child_panels(CardChooserBody *chooser);

/* card_boot_create_save_slot_menu.c */
void *card_boot_create_save_slot_menu(ObjectNodeHeader *init_value, s32 state_value);
void create_next_save_slot_window(CardSaveMenuBody *menu);

/* card_boot_create_slot_selection_menu.c */
void *card_boot_create_slot_selection_menu(ObjectNodeHeader *init_value, s32 unused);

/* card_boot_create_command_panel.c */
ObjectNodeHeader *card_boot_create_command_panel(ObjectNodeHeader *owner);

/* card_boot_destroy_slot_selection_menu.c */
void card_boot_destroy_slot_selection_menu(ObjectNodeHeader *object);

/* card_boot_dispatch_selected_menu_action.c */
void card_boot_dispatch_selected_menu_action(CardSlotMenuState *object);

/* card_boot_enter_copying_progress.c */
void card_boot_enter_copying_progress(CardSlotMenuState *object_data);

/* card_boot_enter_insufficient_space_advice.c */
void card_boot_enter_insufficient_space_advice(CardSaveMenuBody *record_part);

/* card_boot_enter_overwrite_confirmation.c */
void card_boot_enter_overwrite_confirmation(CardSaveMenuBody *menu);

/* card_boot_enter_slot_selection_input.c */
void card_boot_enter_slot_selection_input(CardSlotMenuState *record_data);

/* card_boot_format_card_with_retry.c */
void card_boot_format_card_with_retry(CardFormatOperationBody *state);

/* card_boot_format_command_panel_labels.c */
void card_boot_format_command_panel_labels(CardCommandPanelBody *panel);

/* card_boot_format_saved_slot_details.c */
void card_boot_format_saved_slot_details(struct CardFileListPanel *record);

/* card_boot_handle_format_answer.c */
void card_boot_handle_format_answer(CardFormatOperationBody *state);

/* card_boot_handle_message_dialog_input.c */
void card_boot_handle_message_dialog_input(struct CardMessageDialogBody *menu);

/* card_boot_handle_overwrite_answer.c */
void card_boot_handle_overwrite_answer(CardSaveMenuBody *menu);

/* card_boot_initialize_paired_choice_layout.c */
void card_boot_initialize_paired_choice_layout(struct CardChoiceOwner *state);

/* card_boot_initialize_paired_choice_panel.c */
void card_boot_initialize_paired_choice_panel(struct CardChoiceOwner *record, struct ObjectNodeHeader *owner);

/* card_boot_initialize_save_heading_layout.c */
void card_boot_initialize_save_heading_layout(struct CardHeadingDrawState *object);

/* card_boot_init_command_panel.c */
void card_boot_init_command_panel(void *record, ObjectNodeHeader *owner);

/* card_boot_layout_five_entry_list.c */
void card_boot_layout_five_entry_list(struct CardMessageDialogBody *context);

/* card_boot_layout_left_right_labels.c */
void card_boot_layout_left_right_labels(struct CardChoiceOwner *owner);

/* card_boot_layout_command_panel.c */
void card_boot_layout_command_panel(CardCommandPanelBody *panel);

/* card_boot_link_choice_panel_nodes.c */
struct S_800491F4 *card_boot_link_choice_panel_nodes(struct S_800491F4 **nodes);

/* card_boot_link_command_panel_nodes.c */
struct S_800491F4 *card_boot_link_command_panel_nodes(struct S_800491F4 **input);

/* card_boot_mark_object_complete.c */
void card_boot_mark_object_complete(struct ObjectNodeHeader *object);

/* card_boot_open_save_slot_selection.c */
CardChooser *card_boot_open_save_slot_selection(struct ObjectNodeHeader *request);

/* card_boot_open_selected_request_menu.c */
void card_boot_open_selected_request_menu(CardChooserBody *record);

/* card_boot_refresh_five_slot_selection.c */
void card_boot_refresh_five_slot_selection(CardSlotMenuState *state);

/* card_boot_refresh_paired_choice_labels.c */
void card_boot_refresh_paired_choice_labels(struct CardChoiceOwner *state);

/* card_boot_render_panel_hierarchy.c */
s16 card_boot_render_panel_hierarchy(s32 first_value, s32 second_value, struct CardDisplayNode *third_value);

/* card_boot_reset_command_panel_highlight.c */
void card_boot_reset_command_panel_highlight(CardCommandPanelBody *panel);

/* card_boot_restore_saved_selection_callback.c */
void card_boot_restore_saved_selection_callback(void *object_data);
/* Same-image placement of card_boot_restore_saved_selection_callback at MAIN 0x800261C0. */
void card_boot_restore_save_slot_callback(void *object_data);

/* card_boot_resume_menu_after_slot_refresh.c */
void card_boot_resume_menu_after_slot_refresh(struct CardSlotMenuState *menu);

/* card_boot_return_from_save_menu.c */
void card_boot_return_from_save_menu(CardSaveMenuBody *menu);

/* card_boot_return_from_slot_menu.c */
void card_boot_return_from_slot_menu(CardSlotMenuState *object_data);

/* card_boot_save_selected_slot.c */
void *card_boot_save_selected_slot(CardSaveMenuBody *menu);

/* card_boot_select_copy_source_slot.c */
void card_boot_select_copy_source_slot(struct CardSlotMenuState *menu);

/* card_boot_set_centered_rectangle.c */
u8 *card_boot_set_centered_rectangle(u8 *target, s32 width, s32 height);

/* card_boot_set_menu_choice.c */
void card_boot_set_menu_choice(s32 object_addr, s32 state_value);

/* card_boot_set_paired_choice_animations.c */
void card_boot_set_paired_choice_animations(struct CardChoiceOwner *object, s32 *enable_flags, s32 *active_flags);

/* card_boot_set_slot_details_selection.c */
void card_boot_set_slot_details_selection(ObjectNodeHeader *object, s32 value_7c, s32 value_80);

/* card_boot_set_slot_index_and_owner.c */
void card_boot_set_slot_index_and_owner(struct CardSlotWindow *window, struct ObjectNodeHeader *owner, s32 slot_index);

/* card_boot_set_slot_selection_marker.c */
void card_boot_set_slot_selection_marker(ObjectNodeHeader *object_addr, s32 enable_table);

/* card_boot_show_copy_failure_notice.c */
void card_boot_show_copy_failure_notice(ObjectNodeHeader *value);

/* card_boot_show_copying_progress.c */
void card_boot_show_copying_progress(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_damaged_memory_card_notice.c */
void card_boot_show_damaged_memory_card_notice(ObjectNodeHeader *value);

/* card_boot_show_delete_confirmation.c */
void card_boot_show_delete_confirmation(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_delete_failure_notice.c */
void card_boot_show_delete_failure_notice(ObjectNodeHeader *command_arg);

/* card_boot_show_format_confirmation.c */
void card_boot_show_format_confirmation(ObjectNodeHeader *request_id, s32 *result);

/* card_boot_show_format_failure_notice.c */
void card_boot_show_format_failure_notice(ObjectNodeHeader *value);

/* card_boot_show_format_success_notice.c */
void card_boot_show_format_success_notice(ObjectNodeHeader *input_value);

/* card_boot_show_formatting_progress.c */
void card_boot_show_formatting_progress(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_no_space_card_notice.c */
void card_boot_show_no_space_card_notice(ObjectNodeHeader *value);

/* card_boot_show_no_space_overwrite_notice.c */
void card_boot_show_no_space_overwrite_notice(ObjectNodeHeader *value);

/* card_boot_show_loading_progress.c */
void card_boot_show_loading_progress(ObjectNodeHeader *parent, s32 *result);

/* card_boot_show_no_memory_card_notice.c */
void card_boot_show_no_memory_card_notice(ObjectNodeHeader *context);

/* card_boot_show_no_saved_game_notice.c */
void card_boot_show_no_saved_game_notice(ObjectNodeHeader *value);

/* card_boot_show_overwrite_confirmation.c */
void card_boot_show_overwrite_confirmation(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_overwrite_failure_notice.c */
void card_boot_show_overwrite_failure_notice(ObjectNodeHeader *owner);

/* card_boot_show_overwrite_protected_notice.c */
void card_boot_show_overwrite_protected_notice(ObjectNodeHeader *value);

/* card_boot_show_please_wait_notice.c */
void card_boot_show_please_wait_notice(ObjectNodeHeader *input, s32 *result);

/* card_boot_show_saving_progress.c */
void card_boot_show_saving_progress(ObjectNodeHeader *target, s32 *result);

/* card_boot_start_hardware_counter.c */
void card_boot_start_hardware_counter(void);

/* card_boot_stop_timer_and_init_server.c */
void card_boot_stop_timer_and_init_server(void);

/* card_boot_sum_slot_lookup_values.c */
s32 card_boot_sum_slot_lookup_values(void);

/* card_boot_update_card_chooser_input.c */
void card_boot_update_card_chooser_input(CardChooserBody *body);

/* card_boot_update_copy_destination_selection.c */
void card_boot_update_copy_destination_selection(CardSlotMenuState *menu);

/* card_boot_wait_before_copying_slot.c */
void card_boot_wait_before_copying_slot(void *record_data);

/* card_boot_wait_before_formatting_card.c */
void card_boot_wait_before_formatting_card(CardFormatOperationBody *state);

/* card_boot_wait_before_loading_slot.c */
void card_boot_wait_before_loading_slot(Object_800128C8 *record_data);


/* create_save_heading.c */
ObjectNodeHeader *create_save_heading(ObjectNodeHeader *owner);

/* card_boot_create_choice_panel.c */
ObjectNodeHeader *card_boot_create_choice_panel(ObjectNodeHeader *owner, s32 stored_value);

/* dialog_packet_setup_g00380.c */
void *card_boot_build_paired_dialog_packets(void *buffer, struct CardMessageDialogBody *unused);
void card_boot_init_dialog_packets(struct CardMessageDialogBody *record);

/* dialog_selection_highlight_g00379.c */
void card_boot_highlight_dialog_text_range(s32 entry_base, s32 start_index, s32 entry_count);
void card_boot_position_dialog_selection_marker(CardMessageDialogBody *context, s32 column, s32 mode, s32 row, s32 row_value);
void card_boot_update_message_choice_highlight(CardMessageDialogBody *object);

/* card_boot_stop_timer_and_init_server_g01041.c */
CardChooser *card_boot_open_request_at_screen_center(struct ObjectNodeHeader *request);

/* dispatch_request_mode_two.c */
CardChooser *card_boot_open_request_mode_two(struct ObjectNodeHeader *request);

/* card_boot_clear_slot_words.c */
void card_boot_clear_slot_words(struct CardFileListPanel *object);

/* entry_card_boot_has_selected_channel.c */
void card_boot_init_channel_record(CardChooserBody *record, ObjectNodeHeader *request, s32 value_00);

/* init_card_boot_request_object.c */
struct Node8002BB08 *init_card_boot_request_object(ObjectNodeHeader *request, s32 mode);

/* libcard_init.c */
void libcard_init(s32 slot);

/* libcard_query_status.c */
s16 card_dev_render_panel_hierarchy(void);

/* libcard_select_slot.c */
s32 libcard_select_slot(s32 slot);

/* libcard_start.c */
void libcard_start(void);

/* libcard_stop.c */
void libcard_stop(void);

/* link_save_heading_draw_nodes.c */
struct S_800491F4 *link_save_heading_draw_nodes(void *input);

/* message_dialog_lifecycle_g00381.c */
void card_boot_measure_five_line_message(CardMenuEntry *entry);
void card_boot_bind_message_dialog_record(CardMessageDialogBody *record, ObjectNodeHeader *value_14, s32 entry_index, s32 value_0c, s32 *result);
void card_boot_initialize_message_dialog_layout(struct CardMessageDialogBody *record, ObjectNodeHeader *value_14, s32 entry_index, s32 value_0c, s32 *result);
void card_boot_activate_message_dialog(CardMessageDialogBody *object);
ObjectNodeHeader *card_boot_create_or_reset_message_dialog(ObjectNodeHeader *value_14, s32 entry_index, s32 value_0c, s32 *result);

/* occupied_slot_window_g00386.c */
void card_boot_format_occupied_slot_window(struct CardSlotWindow *slot_owner);
void card_boot_layout_alternate_slot_window(struct CardSlotWindow *context);
void card_boot_populate_slot_window_display(struct CardSlotWindow *window);

/* card_boot_destroy_command_panel.c */
void card_boot_destroy_command_panel(struct ObjectNodeHeader *record);


/* route_save_slot_validation.c */
void route_save_slot_validation(CardSaveMenuBody *context);

/* set_entry_destination_and_value.c */
void position_paired_choice_items(struct CardChoiceOwner *state);

/* set_record_pair_to_one.c */
void set_record_pair_to_one(CardSlotMenuState *record);

/* slot_detail_refresh_g00388.c */
void card_boot_format_empty_slot_guidance(struct CardFileListPanel *context);
void card_boot_format_default_empty_slot_guidance(struct CardFileListPanel *context);

/* link_file_list_node_pointers.c */
void func_80024C48(struct S_800491F4 **target);
void link_file_list_node_pointers(struct S_800491F4 **target);

/* create_next_card_slot_window.c */
void create_next_card_slot_window(CardSlotMenuState *state_arg);

/* enter_save_slot_menu_input.c */
void enter_save_slot_menu_input(CardSaveMenuBody *record_data);

/* card_boot_refresh_copy_slot_markers.c */
void card_boot_refresh_copy_slot_markers(struct CardSlotMenuState *menu);

/* card_boot_release_slot_window_texts.c */
void card_boot_release_slot_window_texts(struct CardSlotWindow *window);

void init_card_file_list_panel(struct CardFileListPanel *panel, ObjectNodeHeader *parent);

typedef struct CardHeadingTemplate {
    s32 word0, word1, word2, word3;
} CardHeadingTemplate;

typedef struct CardHeadingCommon {
    s32 word0, word1, word2;
} CardHeadingCommon;

typedef struct CardHeadingDrawNode {
    s32 unused;
    CardHeadingTemplate *command;
    CardHeadingCommon *common;
    s32 reserved;
} CardHeadingDrawNode;

typedef struct CardHeadingDrawState {
    ObjectNodeHeader *owner;
    u8 pad_04[0xB4];
    MenuDisplayBlock display_block;
    DisplayPositionWords display_vector;
    CardHeadingCommon common;
    u8 pad_E0[0x0C];
    struct S_800491F4 *chain;
    CardHeadingDrawNode *links[4];
    CardHeadingDrawNode nodes[4];
    CardHeadingTemplate commands[4];
} CardHeadingDrawState;

extern CardHeadingTemplate D_8002E5D8;
extern CardHeadingCommon D_8002E5E8;

void initialize_save_heading_draw_state(CardHeadingDrawState *work, s32 count);

void prepare_save_heading_layout(CardHeadingDrawState *work, ObjectNodeHeader *owner);
void release_card_record_handles(ObjectNodeHeader *object);

void card_boot_set_copy_source_marker(ObjectNodeHeader *object_addr, s32 enable_table);

extern char card_play_time_separator_text[0x100];
extern s32 card_slot_detail_icon_words[0x40];
extern CardSaveHeaderPrefix card_save_header_prefix;
extern char D_800282E8[0x100];
extern char card_slot_name_label_message[0x100];

extern CardChooser card_boot_chooser_node;

#endif
