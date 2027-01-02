#ifndef FRONTEND_LIBCARD_H
#define FRONTEND_LIBCARD_H

struct SpriteFrameState;
struct ObjectPosition;
#include "frontend/libcard_callbacks_api.h"
#include "frontend/libcard/slot_list.h"
struct CardSaveImage;
#include "frontend/libcard/save_menu.h"
#include "frontend/libcard/message_dialog.h"
struct ObjectNodeHeader;
struct CardBootSlotDetails;
struct CardChoiceDisplayNode;
#include "frontend/libcard/save_heading.h"
/* Prototypes of the functions defined in src/frontend/libcard/. */

#include "common.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/format_operation.h"
#include "shared/object_node.h"

/* Resident message records: five string pointers followed by four layout bytes.
 * Retail consumers use a 24-byte stride; the full array bound is not established. */
typedef struct CardMenuEntry {
    u8 *lines[5];
    u8 choice_count;
    u8 default_choice;
    u8 max_line_bytes;
    u8 line_count;
} CardMenuEntry;

extern CardMenuEntry card_menu_entry_values[];
/* Three command labels are read; the complete array bound is unestablished. */
extern u8 *card_command_panel_label_messages[];
/* Byte index sequences stop at their node limit; complete bounds are unestablished. */
extern u8 card_choice_chain_indices[];
extern u8 card_panel_chain_indices[];

struct FrameNode;
extern struct FrameNode card_choice_cursor_data;

void card_boot_destroy_card_chooser(ObjectNodeHeader *node);
/* Slot-menu payload: the request returns to its owning card chooser. */
#include "frontend/libcard/slot_menu.h"

/* The text before and after the floor number in a saved slot's details. */
#include "frontend/libcard/slot_details.h"
#include "frontend/card/save_image.h"

void card_boot_refresh_slot_details(struct CardBootSlotDetails *panel);

struct CardChooser;
struct CardMessageDialogBody;
struct SpritePartTexture;
struct CardChoiceOwner;
struct ItemMenuPart;

/* advance_card_boot_stream_pair.c */
void update_card_boot_stream_pair(struct CardChoiceOwner *choice);

/* card_boot_set_slot_details_owner.c */
void card_boot_set_slot_details_owner(ObjectNodeHeader **dest, ObjectNodeHeader *parent);

/* start_title_menu_after_transition.c */
void start_title_menu_after_transition(void *body);

/* card_boot_init_slot_details_frame.c */
void card_boot_init_slot_details_frame(struct CardBootSlotDetails *panel);

/* card_boot_handle_slot_selection_input.c */
void card_boot_handle_slot_selection_input(CardSlotMenuState *menu);

/* card_boot_animate_command_panel_selection.c */
void card_boot_animate_command_panel_selection(CardCommandPanelBody *panel);

/* card_boot_apply_slot_deletion_response.c */
void card_boot_apply_slot_deletion_response(CardSlotMenuState *menu);

/* card_boot_start_command_selection_transition.c */
void card_boot_start_command_selection_transition(ObjectNodeHeader *panel, s32 selected_entry);

/* card_boot_bind_command_panel_resources.c */
void card_boot_bind_command_panel_resources(CardCommandPanelBody *panel);

/* card_boot_bind_save_heading.c */
void card_boot_bind_save_heading(struct CardHeadingDrawState *heading);

/* card_boot_build_resident_bit_mask.c */
s32 card_boot_build_resident_bit_mask(void);

/* card_boot_prepare_save_buffer.c */
void card_boot_prepare_save_buffer(struct CardSaveImage *save, s32 slot_index, s32 mode);

/* card_boot_build_save_description.c */
void card_boot_build_save_description(struct CardSaveImage *save, s32 index);

/* card_boot_build_shaded_panel_packets.c */
union CommandSlot;
void *card_boot_build_shaded_panel_packets(union CommandSlot *start, u32 width, u32 height);

/* card_boot_clear_ten_display_slots.c */
struct CardSlotWindow;
void card_boot_clear_ten_display_slots(struct CardSlotWindow *window);

/* card_boot_close_events_and_resume_timer.c */
void card_boot_close_events_and_resume_timer(void);

/* card_boot_confirm_selected_slot_deletion.c */
void card_boot_confirm_selected_slot_deletion(struct CardSlotMenuState *menu);

/* card_boot_create_menu_child_panels.c */
void card_boot_create_menu_child_panels(CardChooserBody *chooser);

/* card_boot_create_save_slot_menu.c */
ObjectNodeHeader *card_boot_create_save_slot_menu(ObjectNodeHeader *request, s32 mode);
void create_next_save_slot_window(CardSaveMenuBody *menu);

/* card_boot_create_slot_selection_menu.c */
ObjectNodeHeader *card_boot_create_slot_selection_menu(ObjectNodeHeader *request, s32 unused);

/* card_boot_create_command_panel.c */
ObjectNodeHeader *card_boot_create_command_panel(ObjectNodeHeader *owner);

/* card_boot_destroy_slot_selection_menu.c */
void card_boot_destroy_slot_selection_menu(ObjectNodeHeader *object);

/* card_boot_dispatch_selected_menu_action.c */
void card_boot_dispatch_selected_menu_action(CardSlotMenuState *menu);

/* enter_card_write_progress.c */
void enter_card_write_progress(CardSlotMenuState *menu);

/* card_boot_enter_insufficient_space_advice.c */
void card_boot_enter_insufficient_space_advice(CardSaveMenuBody *menu);

/* card_boot_enter_overwrite_confirmation.c */
void card_boot_enter_overwrite_confirmation(CardSaveMenuBody *menu);

/* card_boot_enter_slot_selection_input.c */
void card_boot_enter_slot_selection_input(CardSlotMenuState *menu);

/* card_boot_format_card_with_retry.c */
void card_boot_format_card_with_retry(CardFormatOperationBody *operation);

/* card_boot_format_command_panel_labels.c */
void card_boot_format_command_panel_labels(CardCommandPanelBody *panel);

/* card_boot_format_saved_slot_details.c */
void card_boot_format_saved_slot_details(struct CardBootSlotDetails *panel);

/* card_boot_handle_format_answer.c */
void card_boot_handle_format_answer(CardFormatOperationBody *operation);

/* card_boot_handle_message_dialog_input.c */
void card_boot_handle_message_dialog_input(struct CardMessageDialogBody *menu);

/* card_boot_handle_overwrite_answer.c */
void card_boot_handle_overwrite_answer(CardSaveMenuBody *menu);

/* card_boot_initialize_paired_choice_layout.c */
void card_boot_initialize_paired_choice_layout(struct CardChoiceOwner *choice);

/* card_boot_initialize_paired_choice_panel.c */
void card_boot_initialize_paired_choice_panel(struct CardChoiceOwner *choice, struct ObjectNodeHeader *owner);

/* card_boot_initialize_save_heading_layout.c */
void card_boot_initialize_save_heading_layout(struct CardHeadingDrawState *heading);

/* card_boot_init_command_panel.c */
void card_boot_init_command_panel(CardCommandPanelBody *panel, ObjectNodeHeader *owner);

/* card_boot_position_dialog_text.c */
void card_boot_position_dialog_text(struct CardMessageDialogBody *dialog);

/* card_boot_layout_left_right_labels.c */
void card_boot_layout_left_right_labels(struct CardChoiceOwner *choice);

/* card_boot_layout_command_panel.c */
void card_boot_layout_command_panel(CardCommandPanelBody *panel);

/* card_boot_link_choice_panel_nodes.c */
struct ItemMenuPart *card_boot_link_choice_panel_nodes(CardChoiceDisplayNode **nodes);

/* card_boot_link_command_panel_nodes.c */
struct ItemMenuPart *card_boot_link_command_panel_nodes(CardChoiceDisplayNode **entries);

/* card_boot_mark_node_for_removal.c */
void card_boot_mark_node_for_removal(struct ObjectNodeHeader *object);

/* card_chooser_open_and_close.c */
CardChooser *card_boot_open_save_slot_selection(struct ObjectNodeHeader *request);

/* card_boot_open_selected_request_menu.c */
void card_boot_open_selected_request_menu(CardChooserBody *chooser);

/* card_boot_refresh_five_slot_selection.c */
void card_boot_refresh_five_slot_selection(CardSlotMenuState *menu);

/* card_boot_refresh_paired_choice_labels.c */
void card_boot_refresh_paired_choice_labels(struct CardChoiceOwner *choice);

/* card_boot_reset_command_panel_highlight.c */
void card_boot_reset_command_panel_highlight(CardCommandPanelBody *panel);

/* card_boot_restore_saved_selection_callback.c */
void card_boot_restore_saved_selection_callback(void *body);
/* Same-image placement of card_boot_restore_saved_selection_callback at MAIN 0x800261C0. */
void card_boot_restore_save_slot_callback(void *object_data);

/* card_boot_resume_menu_after_slot_refresh.c */
void card_boot_resume_menu_after_slot_refresh(struct CardSlotMenuState *menu);

/* card_boot_return_from_save_menu.c */
void card_boot_return_from_save_menu(CardSaveMenuBody *menu);

/* card_boot_return_from_slot_menu.c */
void card_boot_return_from_slot_menu(CardSlotMenuState *menu);

/* card_boot_save_selected_slot.c */
void card_boot_save_selected_slot(CardSaveMenuBody *menu);

/* card_boot_select_copy_source_slot.c */
void card_boot_select_copy_source_slot(struct CardSlotMenuState *menu);

/* card_boot_set_centered_rectangle.c */
struct OutlinedGradientCommands *card_boot_set_centered_rectangle(struct OutlinedGradientCommands *target, s32 width,
                                                                  s32 height);

/* card_boot_set_menu_choice.c */
void card_boot_set_menu_choice(CardChooser *chooser, s32 selected_channel);

/* card_boot_set_paired_choice_animations.c */
void card_boot_set_paired_choice_animations(struct CardChoiceOwner *choice, s32 *enable_flags, s32 *changed);

/* card_boot_set_slot_details_selection.c */
void card_boot_set_slot_details_selection(ObjectNodeHeader *object, s32 selected_slot, s32 mode);

/* card_boot_set_slot_index_and_owner.c */
void card_boot_set_slot_index_and_owner(struct CardSlotWindow *window, struct ObjectNodeHeader *owner, s32 slot_index);

/* card_boot_set_slot_selection_marker.c */
void card_boot_set_slot_selection_marker(ObjectNodeHeader *object_addr, s32 show_marker);

/* card_boot_show_copy_failure_notice.c */
void card_boot_show_copy_failure_notice(ObjectNodeHeader *owner);

/* card_boot_show_copying_progress.c */
void card_boot_show_copying_progress(ObjectNodeHeader *owner, s32 *progress_dialog_active);

/* card_boot_show_damaged_memory_card_notice.c */
void card_boot_show_damaged_memory_card_notice(ObjectNodeHeader *owner);

/* card_boot_show_delete_confirmation.c */
void card_boot_show_delete_confirmation(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_delete_failure_notice.c */
void card_boot_show_delete_failure_notice(ObjectNodeHeader *owner);

/* card_boot_show_format_confirmation.c */
void card_boot_show_format_confirmation(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_format_failure_notice.c */
void card_boot_show_format_failure_notice(ObjectNodeHeader *owner);

/* card_boot_show_format_success_notice.c */
void card_boot_show_format_success_notice(ObjectNodeHeader *owner);

/* card_boot_show_formatting_progress.c */
void card_boot_show_formatting_progress(ObjectNodeHeader *owner, s32 *wait_notice_state);

/* card_boot_show_no_space_card_notice.c */
void card_boot_show_no_space_card_notice(ObjectNodeHeader *owner);

/* card_boot_show_no_space_overwrite_notice.c */
void card_boot_show_no_space_overwrite_notice(ObjectNodeHeader *owner);

/* card_boot_show_loading_progress.c */
void card_boot_show_loading_progress(ObjectNodeHeader *parent, s32 *progress_dialog_active);

/* card_boot_show_no_memory_card_notice.c */
void card_boot_show_no_memory_card_notice(ObjectNodeHeader *owner);

/* card_boot_show_no_saved_game_notice.c */
void card_boot_show_no_saved_game_notice(ObjectNodeHeader *owner);

/* card_boot_show_overwrite_confirmation.c */
void card_boot_show_overwrite_confirmation(ObjectNodeHeader *owner, s32 *result);

/* card_boot_show_overwrite_failure_notice.c */
void card_boot_show_overwrite_failure_notice(ObjectNodeHeader *owner);

/* card_boot_show_overwrite_protected_notice.c */
void card_boot_show_overwrite_protected_notice(ObjectNodeHeader *owner);

/* card_boot_show_please_wait_notice.c */
void card_boot_show_please_wait_notice(ObjectNodeHeader *owner, s32 *wait_notice_state);

/* card_boot_show_saving_progress.c */
void card_boot_show_saving_progress(ObjectNodeHeader *owner, s32 *progress_dialog_active);

/* card_boot_start_hardware_counter.c */
void card_boot_start_hardware_counter(void);

/* card_chooser_open_and_close.c */
void card_boot_stop_timer_and_init_server(void);

/* card_boot_sum_slot_lookup_values.c */
s32 card_boot_sum_slot_lookup_values(void);

/* card_boot_update_card_chooser_input.c */
void card_boot_update_card_chooser_input(CardChooserBody *menu);

/* card_boot_update_copy_destination_selection.c */
void card_boot_update_copy_destination_selection(CardSlotMenuState *menu);

void card_boot_wait_before_copying_slot(void *record_data);

/* card_boot_wait_before_formatting_card.c */
void card_boot_wait_before_formatting_card(CardFormatOperationBody *operation);

/* card_boot_wait_before_loading_slot.c */
void card_boot_wait_before_loading_slot(CardSlotMenuState *menu);

/* create_save_heading.c */
ObjectNodeHeader *create_save_heading(ObjectNodeHeader *owner);

/* card_boot_create_choice_panel.c */
ObjectNodeHeader *card_boot_create_choice_panel(ObjectNodeHeader *owner, s32 selection);

/* dialog_frame_setup.c */
void *card_boot_build_paired_dialog_packets(union CommandSlot *buffer, struct CardMessageDialogBody *unused);
void card_boot_init_dialog_packets(struct CardMessageDialogBody *dialog);

/* dialog_choice_highlight.c */
void card_boot_highlight_dialog_text_range(struct SpritePartTexture *entries, s32 start_index, s32 entry_count);
void card_boot_update_message_choice_highlight(CardMessageDialogBody *dialog);

/* card_chooser_open_and_close.c */
CardChooser *card_boot_open_request_at_screen_center(struct ObjectNodeHeader *request);

CardChooser *card_boot_open_request_mode_two(struct ObjectNodeHeader *request);

/* card_boot_clear_slot_detail_draw_commands.c */
void card_boot_clear_slot_detail_draw_commands(struct CardBootSlotDetails *panel);

/* card_boot_init_channel_record.c */
void card_boot_init_channel_record(CardChooserBody *chooser, ObjectNodeHeader *request, s32 mode);

/* card_boot_create_or_reset_chooser.c */
struct CardChooser *card_boot_create_or_reset_chooser(ObjectNodeHeader *request, s32 mode);

/* card_dev_render_panel_hierarchy.c */
s16 card_dev_render_panel_hierarchy(void *body, struct ObjectPosition *position, struct MenuDisplayNode *node);

/* link_menu_parts_by_index.c */
struct ItemMenuPart *link_menu_parts_by_index(struct ItemMenuPart **input);

/* message_dialog_lifecycle.c */
void card_boot_measure_five_line_message(CardMenuEntry *entry);
void card_boot_bind_message_dialog_record(CardMessageDialogBody *dialog, ObjectNodeHeader *owner, s32 entry_index,
                                          s32 mode, s32 *result);
void card_boot_initialize_message_dialog_layout(struct CardMessageDialogBody *dialog, ObjectNodeHeader *owner,
                                                s32 entry_index, s32 mode, s32 *result);
void card_boot_activate_message_dialog(CardMessageDialogBody *dialog);
ObjectNodeHeader *card_boot_create_or_reset_message_dialog(ObjectNodeHeader *owner, s32 entry_index, s32 mode,
                                                           s32 *result);

/* slot_window_layout.c */
void card_boot_format_occupied_slot_window(struct CardSlotWindow *window);
void card_boot_layout_dungeon_save_badge(struct CardSlotWindow *window);
void card_boot_populate_slot_window_display(struct CardSlotWindow *window);

/* card_boot_destroy_command_panel.c */
void card_boot_destroy_command_panel(struct ObjectNodeHeader *header);

/* route_save_slot_validation.c */
void route_save_slot_validation(CardSaveMenuBody *menu);

/* position_paired_choice_items.c */
void position_paired_choice_items(struct CardChoiceOwner *choice);

/* card_boot_focus_slot_list.c */
void card_boot_focus_slot_list(CardSlotMenuState *menu);

/* slot_detail_refresh.c */
void card_boot_format_empty_slot_guidance(struct CardBootSlotDetails *panel);
void card_boot_format_default_empty_slot_guidance(struct CardBootSlotDetails *panel);

/* card_boot_link_slot_details_entries.c */
struct ItemMenuPart *card_boot_link_slot_details_entries(struct CardChoiceDisplayNode **entries);

/* create_next_card_slot_window.c */
void create_next_card_slot_window(CardSlotMenuState *menu);

/* enter_save_slot_menu_input.c */
void enter_save_slot_menu_input(CardSaveMenuBody *menu);

/* card_boot_refresh_copy_slot_markers.c */
void card_boot_refresh_copy_slot_markers(struct CardSlotMenuState *menu);

/* card_boot_release_slot_window_texts.c */
void card_boot_release_slot_window_texts(struct CardSlotWindow *window);

void card_boot_init_slot_details(struct CardBootSlotDetails *panel, ObjectNodeHeader *parent);

void init_save_heading_draw_state(CardHeadingDrawState *heading, s32 count);

void prepare_save_heading_layout(CardHeadingDrawState *heading, ObjectNodeHeader *owner);
void card_boot_remove_save_menu(ObjectNodeHeader *object);

void card_boot_set_copy_source_marker(ObjectNodeHeader *object_addr, s32 show_marker);

extern char card_play_time_separator_text[0x100];
extern void *card_slot_detail_icon_words[0x40]; /* icon command lists: eight active, then the inactive one */
extern CardSaveHeaderPrefix card_save_header_prefix;
extern char card_slot_name_label_message[0x100];

extern CardChooser card_boot_chooser_node;

void card_boot_enter_no_space_card_notice(void *context);

void card_boot_enter_saving_progress(CardSaveMenuBody *menu);
void init_card_choice_templates_b(CardChoiceDisplayNode *entry, MenuDisplayBlock *block, DisplayPositionWords *vector);
void set_save_heading_owner(ObjectNodeHeader **dest, ObjectNodeHeader *owner);

/* Linked copies of card_boot_set_centered_rectangle. */
u8 *card_dev_set_centered_rectangle(u8 *, s32, s32);
u8 *card_dev_set_centered_rectangle_b(u8 *, s32, s32);
struct OutlinedGradientCommands *card_boot_set_centered_rectangle_c(struct OutlinedGradientCommands *target, s32 width,
                                                                    s32 height);

void card_boot_recheck_selected_channel(void);
#endif
