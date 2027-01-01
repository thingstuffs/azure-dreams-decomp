#ifndef MAIN_DATA_H
#define MAIN_DATA_H
#include "frontend/card/save.h"
/* Data declarations for this image. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "shared/sprite_part_command.h"
#include "frontend/card/server_text.h"
#include "shared/timed_stream.h"
#include "slus/display_commands.h"
#include "frontend/settings.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/card/command_panel.h"

/* Data declarations. */

struct CardSaveMenuBody;

struct CardChooserBody;

/* Declared without alignment: the copies of the two templates load them as unaligned words. */
extern ShadedQuadCommand card_message_window_fill_template __attribute__((aligned(1)));
extern u8 card_shaded_panel_packet_tags[];
extern u8 card_boot_slot_details_chain_indices[];
extern s16 card_saved_flag_bit_indices[8];
extern u8 card_saved_building_lookup_bytes[];
extern u8 card_paired_choice_slot_order[][2];
extern s32 card_paired_choice_display_words[];
extern struct FrameNode *card_paired_choice_cursor_templates[];
extern s32 card_paired_choice_initial_enables[2];
extern s32 card_paired_choice_initial_updates[2];
extern void (*card_chooser_status_callbacks[])(struct CardChooserBody *menu);
typedef struct CardSaveDescriptionParts {
    char *slot_prefix;
    char *dungeon;
    char *town;
    char *name_separator;
} CardSaveDescriptionParts;
extern CardSaveDescriptionParts card_save_description_fragments;
extern void *card_boot_empty_slot_messages[3];
extern u8 card_boot_save_heading_message[];
extern SpritePartTexture card_choice_left_label_payload[];
extern SpritePartTexture card_choice_right_label_payload[];
extern ObjectNodeHeader card_boot_slot_selection_menu_node;
extern SpritePartCommand settings_screen_panel_sprite_source[];
extern s32 card_boot_slot_details_piece_0_parts;
extern s32 card_boot_slot_details_piece_1_parts;
extern s32 card_boot_slot_details_piece_2_parts;
extern void *card_boot_empty_slot_display_payload;
extern SpritePartTexture card_dev_command_panel_sprite_commands[];
/* First texture command word for the left row (flags, code and two signed offsets). */
extern u32 card_dev_row_left_sprite_commands;
/* First texture command word for the right row (flags, code and two signed offsets). */
extern u32 card_dev_row_right_sprite_commands;
extern s32 card_dev_selected_slot_marker_commands[];
extern s32 card_dev_slot_option_sprite_commands;
extern s32 card_dev_selected_slot_sprite_commands;
extern s32 card_dev_title_layout_sprite_commands;
extern SpritePartCommand title_screen_sprite_parts[23];

extern SpriteSourceEntry title_cursor_right_frames[];
extern SpriteSourceEntry title_cursor_left_frames[];
extern u8 *settings_screen_title_text_pointer;
extern u8 *settings_top_section_label_pointers[2];
extern u8 *settings_top_choice_label_pointers[2];
extern u8 *settings_volume_section_label_pointers[4];
extern u8 *settings_volume_heading_label_pointers[2];
extern u8 *settings_color_section_label_pointers[2];
extern u8 *settings_color_channel_label_pointers[3];
extern u8 *settings_footer_label_pointers[27];
extern u16 settings_cursor_default_x[];
extern u16 settings_cursor_toggled_x[];
extern u16 settings_cursor_y_by_row[];
extern s32 dev_card_remaining_8k_blocks[2];

/* Static objects supplied by the MAIN card server. */
extern struct CardBackgroundObject card_background_object;
/* init_card_sme_object clears the full 0x180-byte body on reuse. */
typedef struct CardDevSmeObject {
    ObjectNodeHeader node;
    CardDevMenu4 body;
} CardDevSmeObject;
extern CardDevSmeObject card_sme_object;

extern u8 card_dialog_frame_flags[];
extern s32 card_selected_slot_label_source;
extern s32 card_dev_slot_option_text;
extern s16 card_slot_title_separator_text[];
extern s32 card_slot_details_text_source[];
extern s16 card_slot_extra_detail_suffix_text[];
extern s16 card_dev_play_time_separator_text[];
extern s16 card_slot_details_footer_source[];
extern u8 card_dev_low_blocks_top_message[];
extern u8 card_dev_low_blocks_bottom_message[];
extern u8 card_dev_remaining_saves_suffix_text[];
extern short card_dev_save_title_template[];
struct CardSaveOperationBody;

struct CardDevAllocatedObject;
extern void (*card_object_callbacks[])(struct CardDevAllocatedObject *object);
typedef struct CardDevDialogLayout {
    u8 columns;
    u8 line_count;
    u8 choice_count;
    u8 default_choice;
} CardDevDialogLayout;
extern CardDevDialogLayout card_dev_dialog_layouts[];
/* The four row labels. */
extern u8 *card_dev_command_panel_row_label_pointers[CARD_OPTION_COUNT];
extern u8 card_dev_command_panel_template[];
/* First packed word of the slot window link indices. The panel linker takes a separate entry limit. */
extern u32 card_dev_slot_window_template;
/* First packed word of the background dialog link indices. The panel linker takes a separate entry limit. */
extern u32 card_background_dialog_template;
extern u8 card_background_border_packet_tag_bytes[];
extern const char *card_slot_extra_detail_prefix_strings[];
typedef struct CardStatusIconLists {
    void *active[10];
    void *inactive;
} CardStatusIconLists;
extern CardStatusIconLists card_slot_status_icon_payloads;
extern u8 card_dev_slot_pair_row_mapping[][2];
extern s32 card_dev_initial_slot_enabled_flags[2];
extern s32 card_dev_initial_slot_update_flags[2];
/* First packed word of the slot row link indices. The panel linker takes a separate entry limit. */
extern u32 card_dev_slot_rows_template;
extern s32 card_dev_slot_panel_label_message;
extern short card_dev_save_header_template[];
extern void (*card_dev_chooser_status_callbacks[])(struct CardChooserBody *menu);
extern s32 card_slot_state_repeat_count[];
extern s32 card_last_polled_slot_state[];
extern s32 card_channel_state_repeat_count[];
extern s32 card_last_polled_channel_event[];
extern s32 dev_card_sw_done_event;
extern s32 dev_card_sw_error_event;
extern s32 dev_card_sw_timeout_event;
extern s32 dev_card_sw_new_event;
extern s32 dev_card_hw_done_event;
extern s32 dev_card_hw_error_event;
extern s32 dev_card_hw_timeout_event;
extern s32 dev_card_hw_new_event;
extern s32 card_stable_slot_state[];
extern CardChooserPresence card_debounced_channel_flags;
extern s32 card_dev_hardware_status;
extern ObjectNodeHeader card_message_object[];
extern u16 card_message_object_flags;
extern s32 card_message_object_mode;
extern ObjectNodeHeader card_dev_options_object[];
extern u16 card_options_object_flags;
extern ObjectNodeHeader card_dev_slot_object[];
extern u16 card_slot_object_flags;
extern u16 card_slot_screen_effect_flags;
extern ShadedQuadCommand card_dev_dialog_quad_template __attribute__((aligned(1)));
extern u8 attract_scene_index[];
extern s32 dev_card_directory_counts[];
extern u8 save_heading_chain_indices[];
extern u8 settings_palette_rect[8];

/* Imported data that no C file defines. */

extern MainCardDirectoryEntry dev_card_directory[];

extern u8 card_dialog_window_packet_tags[];
/* Extent, edge colour and centre colour of the three background fans. */
typedef struct CardFanDefaults {
    s32 extent;
    s32 edge_color;
    s32 center_color;
} CardFanDefaults;
extern CardFanDefaults card_background_base_fan_defaults;
extern CardFanDefaults card_background_alternate_fan_defaults;
extern CardFanDefaults card_background_fan_defaults;
extern s16 card_boot_alternate_slot_display_payload;
extern char card_boot_saved_slot_detail_blank_text[0x100];
extern u32 card_dev_slot_menu_entry_0_display_payload;
extern u32 card_dev_slot_menu_entry_1_display_payload;
extern u8 *card_dev_title_text_table[];
extern u32 card_dialog_template;
extern const char card_directory_search_wildcard[];
extern char *card_save_description_fragment_3_alias;
extern const char card_slot_file_name_prefix[];

#endif
