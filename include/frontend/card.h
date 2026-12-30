#ifndef FRONTEND_CARD_H
#define FRONTEND_CARD_H
/* Prototypes of the functions defined in src/frontend/card/. */

#include "common.h"
#include "frontend/card/card_status.h"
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
#include "engine/menu/backdrop.h"
#include "shared/object_node.h"

#include "frontend/card/save_slot.h"

/* CARD_DEV effect mode shared by the card and town devkit entry points. */
extern s8 card_dev_effect_mode;

struct ObjectNodeHeader;
struct CardSlotMenuState;
struct SettingsOwnerLinkedBody;
struct SpriteFrameState;
struct Menu;
struct CardDevDialogDisplay;
struct CardDevSlotDetails;
struct CardDevSlotScreenBody;
struct MenuDisplayNode;
struct CardDevMenuEntry;
struct S_8001EC4C_0;
struct ObjectNodeHeader;

/* The background creator clears 0x304 bytes and binds its seven display rows.
 * The first, sixth and seventh rows draw distinct packet buffers. */
typedef struct CardBackgroundBody {
    ObjectNodeHeader *owner;
    s32 *selection_flag;
    CommandSlot base_fan_packets[BACKDROP_COMMAND_SLOTS]; /* a fan, its colours and a draw mode, as the next two */
    CommandSlot alternate_packets[BACKDROP_COMMAND_SLOTS];
    CommandSlot selected_packets[BACKDROP_COMMAND_SLOTS];
    CommandSlot shared_packets[BACKDROP_COMMAND_SLOTS];
    MenuDisplayBlock template_block;
    StorageVector template_vector;
    s32 entry_vector[3];
    MenuDisplayNode template_node;
    CardDevMenuEntry **entry_table;
    CardDevMenuEntry entries[7];
    MenuDisplayBlock display_blocks[7];
} CardBackgroundBody;

/* CardBackgroundBody.entry_table indexes the fan and tile display nodes. */
enum CardBackgroundEntry {
    CARD_BG_BASE_FAN = 0, /* Draw the full ellipse behind the corner glows */
    CARD_BG_BOTTOM_RIGHT = 1, /* Draw the shared tile at the bottom right */
    CARD_BG_BOTTOM_LEFT = 2, /* Draw the shared tile at the bottom left */
    CARD_BG_TOP_RIGHT = 3, /* Draw the shared tile at the top right */
    CARD_BG_TOP_LEFT = 4, /* Draw the shared tile at the top left */
    CARD_BG_ALTERNATE = 5, /* Show the left corner glow when the selection flag is clear */
    CARD_BG_SELECTED = 6, /* Show the mirrored glow on the right when the selection flag is set */
};

/* The static node of the card background and its body. */
typedef struct CardBackgroundObject {
    ObjectNodeHeader node;
    CardBackgroundBody body;
} CardBackgroundObject;

/* bind_dialog_template.c */
MenuDisplayNode *bind_dialog_template(CardChoiceDisplayNode **entries);

/* card_dev_build_remaining_saves_text.c */
void card_dev_build_remaining_saves_text(struct CardDevSlotDetails *panel);

/* card_animate_selection_marker_rows.c */
void card_animate_selection_marker_rows(CardDevCommandPanel *panel);

/* card_background_bind_dialog_template.c */
MenuDisplayNode *card_background_bind_dialog_template(struct CardDevMenuEntry **entries);

/* card_dev_bind_slot_window_template.c */
MenuDisplayNode *card_dev_bind_slot_window_template(CardDevMenuEntry **entries);

/* card_background_build_border_packets.c */
union CommandSlot;
void *card_background_build_border_packets(union CommandSlot *slot, s32 width, s32 height);

/* card_background_build_draw_packets.c */
CommandSlot *card_background_build_draw_packets(CommandSlot *slot);

/* card_background_init_components.c */
void card_background_init_components(struct CardBackgroundBody *background);

/* card_background_init_entry_tables.c */
void card_background_init_entry_tables(struct CardBackgroundBody *background, s32 entry_count);

/* card_background_init_overlay_prims.c */
CommandSlot *card_background_init_overlay_prims(CommandSlot *slot);

/* card_background_init_prims.c */
CommandSlot *card_background_init_prims(CommandSlot *slot);

/* card_background_init_selected_prims.c */
CommandSlot *card_background_init_selected_prims(CommandSlot *slot);

/* card_background_layout_entries.c */
void card_background_layout_entries(struct CardBackgroundBody *background);

/* card_background_set_word.c */
void card_background_set_word(struct CardBackgroundBody *background, struct ObjectNodeHeader *owner);

/* card_boot_update_slot_outputs.c */
void card_boot_update_slot_outputs(CardDevSlotMenu *panel, s32 *enabled, s32 *changed);

/* card_build_selected_slot_details.c */
void card_build_selected_slot_details(struct CardDevSlotDetails *panel);

/* card_choice_state.c */
void card_boot_set_paired_choice_selection(struct ObjectNodeHeader *object_addr, s32 selection);
void card_boot_update_paired_choice_animations(struct ObjectNodeHeader *base_addr, s32 *enable_flags, s32 *changed);

/* card_dev_start_load_after_clear.c */
s32 card_dev_start_load_after_clear(void);

/* card_dev_begin_option_row_transition.c */
void card_dev_begin_option_row_transition(ObjectNodeHeader *object, s32 target_row);

/* card_dev_bind_panel_template.c */
MenuDisplayNode *card_dev_bind_panel_template(CardMenuDisplayNode **entries);

/* card_dev_bind_row_labels.c */
void card_dev_bind_row_labels(struct CardDevCommandPanel *panel);

/* card_dev_bind_slot_label.c */
void card_dev_bind_slot_label(CardDevMenu4 *panel);

/* card_dev_bind_slot_rows_template.c */
MenuDisplayNode *card_dev_bind_slot_rows_template(struct CardDevMenuEntry **entries);

/* card_dev_build_slot_path.c */
void card_dev_build_slot_path(char *path, s32 entry_index);

/* card_dev_cache_slot_summary.c */
void card_dev_cache_slot_summary(void);

/* card_dev_calc_remaining_8k_blocks.c */
s32 card_dev_calc_remaining_8k_blocks(s32 entry_count);

/* card_dev_clear_object_state.c */
void card_dev_clear_object_state(CardDevMenu10 *window);

/* card_dev_clear_op_no_card.c */
s32 card_dev_clear_op_no_card(void);

/* card_dev_clear_op_failed.c */
s32 card_dev_clear_op_failed(void);

/* card_dev_clear_window_draw_commands.c */
void card_dev_clear_window_draw_commands(CardDevMenu10 *window);

/* card_dev_close_events.c */
void card_dev_close_events(void);

/* install_pending_completion_callback.c */
void install_pending_completion_callback(CardSaveOperationBody *operation);

/* card_dev_count_cached_slots.c */
s32 card_dev_count_cached_slots(void);

/* card_dev_create_slot_screen_objects.c */
void card_dev_create_slot_screen_objects(CardChooserBody *menu);

/* card_dev_dispatch_save_option.c */
void card_dev_dispatch_save_option(CardSaveOperationBody *menu);

/* card_dev_drain_software_events.c */
void card_dev_drain_software_events(void);

/* card_dev_drain_hardware_events.c */
void card_dev_drain_hardware_events(void);

/* card_dev_open_file_management_chooser.c */
void card_dev_open_file_management_chooser(struct ObjectNodeHeader *request);

/* card_dev_open_normal_save_chooser.c */
void card_dev_open_normal_save_chooser(struct ObjectNodeHeader *request);

/* card_dev_open_dungeon_save_chooser.c */
void card_dev_open_dungeon_save_chooser(struct ObjectNodeHeader *request);

/* card_dev_event_error_handler.c */
s32 card_dev_event_error_handler(void);

/* card_dev_event_ioe_handler.c */
s32 card_dev_event_ioe_handler(void);

/* card_dev_event_new_handler.c */
s32 card_dev_event_new_handler(void);

/* card_dev_event_timeout_handler.c */
s32 card_dev_event_timeout_handler(void);

/* card_dev_mark_node_for_removal.c */
void card_dev_mark_node_for_removal(ObjectNodeHeader *node);

/* card_dev_mark_required_node_for_removal.c */
void card_dev_mark_required_node_for_removal(ObjectNodeHeader *slot);

/* card_dev_get_op_state.c */
s32 card_dev_get_op_state(void);

/* card_dev_get_remaining_block_summary.c */
s32 card_dev_get_remaining_block_summary(void);

/* card_dev_get_slot_marker.c */
s32 card_dev_get_slot_marker(s32 record_index);

/* card_dev_get_selected_channel_index.c */
s32 card_dev_get_selected_channel_index(void);

/* card_dev_init.c */
void card_dev_init(void);

/* card_dev_init_command_panel_frame.c */
void card_dev_init_command_panel_frame(MenuDisplayNode *node, MenuDisplayBlock *block, StorageVector *vector);

/* card_dev_bind_row_draw_commands.c */
void card_dev_bind_row_draw_commands(CardDevMenu4 *panel);

/* card_dev_init_row_layout.c */
void card_dev_init_row_layout(struct CardDevCommandPanel *panel, s32 unused_row_y, s32 unused_lower_y, s32 unused_row);

/* card_dev_init_row_panel.c */
void card_dev_init_row_panel(struct CardDevCommandPanel *panel);

/* card_dev_init_row_tables.c */
void card_dev_init_row_tables(struct CardDevCommandPanel *panel);

/* card_dev_init_row_view.c */
void card_dev_init_row_view(CardDevMenuEntry *entry, MenuDisplayBlock *placement, s32 *settings, s32 row_index);

/* card_dev_init_slot_pair.c */
void card_dev_init_slot_pair(CardDevSlotMenu *panel);

/* card_dev_advance_slot_stream_pair.c */
void card_dev_advance_slot_stream_pair(CardDevSlotMenu *panel);

/* card_dev_init_view_defaults.c */
void card_dev_init_view_defaults(MenuDisplayNode *node, MenuDisplayBlock *block, StorageVector *vector);

/* card_dev_layout_option_entries.c */
void card_dev_layout_option_entries(CardDevMenu10 *window);

/* card_dev_layout_occupied_slot_entries.c */
void card_dev_layout_occupied_slot_entries(CardDevMenu10 *window);

/* card_dev_layout_title_entries.c */
void card_dev_layout_title_entries(CardDevMenu10 *window);

/* card_dev_layout_choice_pair_cursors.c */
void card_dev_layout_choice_pair_cursors(CardDevSlotMenu *panel);

/* card_dev_layout_choice_pair_sprites.c */
void card_dev_layout_choice_pair_sprites(CardDevSlotMenu *menu);

/* card_dev_load_forward_object_value.c */
void card_dev_forward_save_screen_request(CardDevSaveDestinationScreen *screen, struct ObjectNodeHeader *request);

/* card_dev_load_set_object_value.c */
void card_dev_store_save_screen_request(CardDevSaveDestinationScreen *screen, struct ObjectNodeHeader *request);

/* card_dev_load_slot_metadata.c */
s32 card_dev_load_slot_metadata(s32 slot_index);

/* card_dev_wait_before_save_write.c */
void card_dev_wait_before_save_write(CardDevSaveDestinationScreen *screen);

/* card_dev_no_op_save.c */
void noop_card_dev_save(struct CardDevSaveWork *save);

/* card_dev_open_events.c */
void card_dev_open_events(void);

/* card_dev_print_status.c */
void card_dev_print_status(void);

/* card_dev_read_file_units_128.c */
s32 card_dev_read_file_units_128(const char *file_path, void *buffer, s32 unit_count, s32 unit_offset);

/* card_dev_destroy_command_panel.c */
void card_dev_destroy_command_panel(ObjectNodeHeader *node);

/* release_card_screen_parts.c */
void release_card_screen_parts(ObjectNodeHeader *node);

/* card_dev_release_slot_window_texts.c */
void card_dev_release_slot_window_texts(CardDevMenu10 *window);

/* card_dev_refresh_slot_outputs.c */
void card_dev_refresh_slot_outputs(ObjectNodeHeader *node, s32 *enabled, s32 *changed);

/* card_dev_reset_object_tint.c */
void card_dev_reset_object_tint(CardDevSlotWindow *window);

/* card_dev_run_init_hook.c */
void card_dev_run_init_hook(CardSaveOperationBody *menu, struct ObjectNodeHeader *request);

/* card_dev_erase_temp_slot_file.c */
void card_dev_erase_temp_slot_file(void);

/* card_dev_wait_before_slot_load.c */
void card_dev_wait_before_slot_load(CardSaveOperationBody *menu);

/* card_dev_prompt_delete_or_report_empty_slot.c */
void card_dev_prompt_delete_or_report_empty_slot(CardSaveOperationBody *task);

/* card_dev_select_background_draw_commands.c */
void card_dev_select_background_draw_commands(struct CardBackgroundBody *background);

/* card_dev_set_object_value.c */
void card_dev_set_object_value(CardSaveOperationBody *menu, struct ObjectNodeHeader *request);

/* card_dev_set_chooser_request_and_mode.c */
void card_dev_set_chooser_request_and_mode(CardChooserBody *menu, struct ObjectNodeHeader *request, s32 mode);

/* card_dev_set_slot_value_checked.c */
void card_dev_set_slot_value_checked(ObjectNodeHeader *node, s32 selection);

/* card_dev_set_word.c */
void card_dev_set_word(CardDevCommandPanel *panel, struct ObjectNodeHeader *owner);

/* card_dev_show_copy_failure_notice.c */
void card_dev_show_copy_failure_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_copying_progress.c */
void card_dev_show_copying_progress(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_damaged_memory_card_notice.c */
void card_dev_show_damaged_memory_card_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_delete_confirmation.c */
void card_dev_show_delete_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_delete_failure_notice.c */
void card_dev_show_delete_failure_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_format_confirmation.c */
void card_dev_show_format_confirmation(struct ObjectNodeHeader *owner, s32 *answer_slot);

/* card_dev_show_format_failure_notice.c */
void card_dev_show_format_failure_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_format_success_notice.c */
void card_dev_show_format_success_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_formatting_progress.c */
void card_dev_show_formatting_progress(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_insufficient_space_card_advice.c */
void card_dev_show_insufficient_space_card_advice(struct ObjectNodeHeader *owner);

/* card_dev_show_insufficient_space_overwrite_advice.c */
void card_dev_show_insufficient_space_overwrite_advice(struct ObjectNodeHeader *owner);

/* card_dev_show_load_failure_notice.c */
void card_dev_show_load_failure_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_loading_progress.c */
void card_dev_show_loading_progress(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_no_memory_card_notice.c */
void card_dev_show_no_memory_card_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_overwrite_confirmation.c */
void card_dev_show_overwrite_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_overwrite_failure_notice.c */
void card_dev_show_overwrite_failure_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_overwrite_protected_notice.c */
void card_dev_show_overwrite_protected_notice(struct ObjectNodeHeader *owner);

/* card_dev_show_please_wait_notice.c */
void card_dev_show_please_wait_notice(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_show_saving_progress.c */
void card_dev_show_saving_progress(struct ObjectNodeHeader *owner, s32 *result_slot);

/* card_dev_close_events_and_return_to_title.c */
void card_dev_close_events_and_return_to_title(void);

/* card_dev_start_loaded_game_scene.c */
void card_dev_start_loaded_game_scene(CardSaveOperationBody *menu);

/* card_dev_store_save_xor_checksum.c */
void card_dev_store_save_xor_checksum(CardDevSaveWork *save);

/* card_dev_store_word.c */
void card_dev_store_word(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner);

/* card_dev_update_save_destination_highlight.c */
void card_dev_update_save_destination_highlight(CardDevSaveDestinationScreen *screen);

/* card_dev_update_menu_input.c */
void card_dev_update_menu_input(CardSaveOperationBody *root);

/* card_dev_update_save_slot_selection.c */
void card_dev_update_save_slot_selection(CardSaveOperationBody *menu);

/* card_dev_refresh_slot_pair_display.c */
void card_dev_refresh_slot_pair_display(CardDevSlotMenu *panel);

/* card_dev_verify_save_xor_checksum.c */
s32 card_dev_verify_save_xor_checksum(CardDevSaveWork *save);

/* card_dev_start_info_request.c */
s32 card_dev_start_info_request(s32 channel);

/* card_dev_write_file_units_128.c */
s32 card_dev_write_file_units_128(const char *filename, void *buffer, s32 unit_count, s32 unit_offset, s32 skip_create);

/* card_dev_write_save_via_temporary_path.c */
s32 card_dev_write_save_via_temporary_path(s32 entry_id, struct CardDevSaveWork *save);
/* Devkit server calls to the same row at 0x80402084. */

/* card_devkit_set_copy_source_marker.c */
void card_devkit_set_copy_source_marker(CardDevSlotWindow *panel, s32 flag);

/* card_devkit_set_window_selection_marker.c */
void card_devkit_set_window_selection_marker(CardDevSlotWindow *panel, s32 flag);

/* card_boot_directory_and_format.c */
s32 count_entries_matching_search_path(void);
s32 card_boot_calc_remaining_8k_blocks(s32 entry_count);
s32 card_boot_has_directory_name_prefix(s32 count, const char *text);
s32 card_boot_format_card_and_wait(s32 card_slot);
void card_boot_build_slot_path(char *dest, s32 suffix_index);

/* card_info_bind_template.c */
MenuDisplayNode *card_info_bind_template(struct CardDevMenuEntry **entries);

/* card_info_set_value_and_refresh.c */
void card_info_set_value_and_refresh(struct ObjectNodeHeader *object, s32 selected_slot);

/* card_info_set_word.c */
void card_info_set_word(struct CardDevSlotDetails *panel, struct ObjectNodeHeader *owner);

/* card_save_request.c */
void card_boot_set_save_menu_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request);
void card_boot_initialize_save_menu_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request);

/* slot_menu_request.c */
void card_boot_initialize_slot_menu_request(struct CardSlotMenuState *menu, struct ObjectNodeHeader *request);

/* save_menu_completion.c */
void release_card_records_and_request_scene_state_three(CardSaveMenuBody *menu);
void card_boot_refresh_five_slot_objects(CardSaveMenuBody *menu);

/* slot_window_refresh.c */
void card_boot_clear_slot_selection_marker(struct ObjectNodeHeader *object);
void card_boot_refresh_slot_window(struct ObjectNodeHeader *object);

/* MAIN card server placement of card_boot_refresh_slot_window at 0x80404688. */
void card_dev_refresh_slot_window_display(struct CardDevSlotWindow *window);

/* card_sme_resume_input_when_task_done.c */
void card_sme_resume_input_when_task_done(CardChooserBody *menu);

/* card_sme_fade_entry.c */
void card_sme_release_entry_text(CardDevMenu4 *panel);

/* card_sme_set_word.c */
void card_sme_set_word(CardDevMenu4 *panel, struct CardDevSaveDestinationNode *owner);

/* center_card_dialog_frame.c */
void center_card_dialog_frame(CardDevDialogDisplay *dialog);

/* card_dev_reset_operation_and_drain_events.c */
void card_dev_reset_operation_and_drain_events(void);

/* dismiss_card_message_when_result_zero.c */
void dismiss_card_message_when_result_zero(struct CardDevDialogDisplay *dialog);
void layout_last_row_item(CardDevDialogDisplay *dialog);

/* layout_slot_window_entries.c */
void layout_slot_window_entries(CardDevMenu10 *window);

/* card_dev_release_dialog_texts.c */
void card_dev_release_dialog_texts(CardDevDialogDisplay *dialog);

/* set_value_output_position.c */
void set_value_output_position(struct SettingsOwnerLinkedBody *body, ObjectPosition *position,
                               struct SpriteFrameState *sprite);

/* find_text_word_bounds.c */
void compute_text_word_bounds(u8 *text, s32 limit, s32 *start_out, s32 *length_out, s32 *chars_before_out);

/* card_dev_start_slot_load_or_report_empty.c */
void card_dev_start_slot_load_or_report_empty(CardSaveOperationBody *task);

/* init_card_background_object.c */
void *init_card_background_object(struct ObjectNodeHeader *owner, s32 *selection_flag);

/* init_card_info_object.c */
void *init_card_info_object(struct ObjectNodeHeader *owner, s32 selected_slot);

/* init_card_options_object.c */
ObjectNodeHeader *init_card_options_object(ObjectNodeHeader *owner);

/* init_card_slot_object.c */
ObjectNodeHeader *init_card_slot_object(ObjectNodeHeader *owner);

/* init_card_sme_object.c */
ObjectNodeHeader *init_card_sme_object(struct CardDevSaveDestinationNode *owner);

/* init_card_window_slot_object.c */
CardDevSlotWindow *init_card_window_slot_object(ObjectNodeHeader *owner, s32 slot_index);

/* init_dialog_object.c */
void init_dialog_object(struct CardDevDialogDisplay *dialog);

/* init_frame_primitive_pairs.c */
ColorCommand *init_frame_primitive_pairs(ColorCommand *buffer, struct CardDevDialogDisplay *dialog);

/* init_menu_entry_pointers.c */
void init_menu_entry_pointers(struct CardDevDialogDisplay *dialog, s32 entry_count);

/* init_menu_row_entry.c */
ColorCommand *init_menu_row_entry(CardDevDialogDisplay *unused_dialog, ColorCommand *command, s32 glyph_count);

/* mark_node_for_removal.c */
void mark_node_for_removal(unsigned short *node_body);

/* no_op_card_hook.c */
void noop_card_save_hook(struct CardSaveImage *save);

/* The selected initializer receives the whole node. Its update receives the body at +0x20. */
typedef struct CardDevLinkedValue {
    s32 *result_slot;
    s32 operation_index;
} CardDevLinkedValue;

typedef struct CardDevAllocatedObject {
    ObjectNodeHeader node;
    CardDevLinkedValue body;
} CardDevAllocatedObject;

CardDevAllocatedObject *create_card_object(s32 unused, s32 *result_slot, s32 init_index);
void refresh_object_value(ObjectNodeHeader *node);

/* card_dev_recheck_selected_channel.c */
void card_dev_recheck_selected_channel(void);

/* create_title_menu_when_task_done.c */
void create_title_menu_when_task_done(void *body);

/* card_boot_save_slot_copy.c */
void init_save_description(struct CardSaveImage *save, s32 record_index);
void write_save_and_refresh_slot_windows(struct CardSlotMenuState *menu);

/* save_file_load_and_write.c */
s32 card_boot_verify_save_xor_checksum(CardSaveImage *save);
s32 card_boot_write_save_via_temporary_path(s32 slot, CardSaveImage *save);
s32 card_boot_load_save_and_clear_marker(s32 entry_index, CardSaveImage *save, s32 update_entry);

/* set_card_selection_state.c */
void set_card_selection_state(s32 select_second);

/* set_layout_params.c */
void set_layout_params(struct CardDevDialogDisplay *dialog, struct ObjectNodeHeader *owner, s32 layout_index, s32 mode,
                       s32 *result_slot);

/* toggle_card_selection_state.c */
void toggle_card_selection_state(void);

/* close_card_message_and_return_selection.c */
s32 close_card_message_and_return_selection(s32 flag_linked_object);

/* update_card_object_and_linked_value.c */
void update_card_object_and_linked_value(CardDevLinkedValue *body, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

void card_boot_open_events(void);
void card_boot_init_server(void);
void card_boot_close_events(void);

struct MenuLineBody;

extern s32 card_dev_saved_slot_marker_commands[];

void card_dev_initialize_background(CardBackgroundBody *background, ObjectNodeHeader *owner);

extern s32 card_dev_saved_slot_marker_commands[];

extern u8 card_save_screen_storage[0x1C];

void card_dev_init_slot_entry_tables(CardDevSlotMenu *menu, s32 entry_count);

void card_dev_initialize_slot_window(struct CardDevMenu10 *window, struct ObjectNodeHeader *owner, s32 slot_index);

struct CardSaveOperationBody;

/* card_dev_init_row_layout at 0x80403738. */

/* card_dev_store_save_xor_checksum at 0x80401F98. */

/* card_dev_show_loading_progress at 0x804031E4. */

/* card_dev_show_overwrite_failure_notice at 0x80403144. */

/* Linked copy of install_pending_completion_callback. */
void func_804069FC(struct CardSaveOperationBody *);

/* card_dev_show_formatting_progress at 0x8040316C. */

/* card_dev_show_please_wait_notice at 0x8040311C. */

/* card_dev_begin_option_row_transition at 0x80403D7C. */

/* card_dev_show_delete_failure_notice at 0x804033C4. */

/* card_background_build_border_packets at 0x80404DEC. */

/* card_dev_build_slot_path at 0x80401BF4. */

/* card_dev_read_file_units_128 at 0x80401C70. */

/* card_dev_write_file_units_128 at 0x80401D28. */

void card_build_slot_or_empty_text(struct CardDevSlotDetails *panel);

#endif
