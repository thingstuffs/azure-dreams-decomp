#ifndef MAIN_DATA_H
#define MAIN_DATA_H
/* Data declarations for this image. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "shared/sprite_part_command.h"
#include "frontend/card/server_text.h"
#include "shared/timed_stream.h"
#include "frontend/settings.h"

/* Data declarations. */
extern s16 D_80011F48;



/* Address alias for card_boot_apply_slot_deletion_response. */
struct CardSlotMenuState;
void D_80025788(struct CardSlotMenuState *menu);
/* Installed address of card_boot_restore_saved_selection_callback. */
void D_800261C0(void *object_data);
struct Object_800128C8;
/* Installed address of card_boot_poll_status_and_dismiss_dialog. */
void D_800261F0(struct Object_800128C8 *record_data);
void D_800263C0(struct CardSlotMenuState *);
struct CardSaveMenuBody;
void D_8002644C(struct CardSaveMenuBody *);

struct CardChooserBody;
void D_800274D8(struct CardChooserBody *menu);



void D_80027A9C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 card_message_window_fill_template[ ];
extern u8 card_shaded_panel_packet_tags[ ];
extern u8 card_file_list_chain_indices;
extern s16 card_saved_flag_bit_indices[ 8 ];
extern u8 card_saved_building_lookup_bytes[ ];
extern u8 card_paired_choice_slot_order[ ];
extern s32 card_paired_choice_display_words[ ];
extern s32 card_paired_choice_cursor_templates[ ];
extern s32 card_paired_choice_initial_enables[2];
extern s32 card_paired_choice_initial_updates[2];
extern void (*card_chooser_status_callbacks[])(struct CardChooserBody *menu);
extern s32 card_save_description_fragments[ ];
extern void *card_boot_empty_slot_messages[ 3 ];
extern u8 card_boot_save_heading_message[ ];
extern SpritePartTexture card_choice_left_label_payload[];
extern SpritePartTexture card_choice_right_label_payload[];
extern u8 card_command_panel_object[ ];
extern u8 card_boot_slot_window_nodes[ ];
extern u8 card_rotated_grid_object[ ];
extern ObjectNodeHeader card_boot_slot_selection_menu_node;
extern u8 card_boot_choice_panel_node[ ];
extern u8 card_save_heading_object[ ];
s32 text_sprite_builder_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpritePartCommand settings_screen_panel_sprite_source[];
extern s32 card_file_list_entry_0_display_payload;
extern s32 card_file_list_entry_1_display_payload;
extern s32 card_file_list_entry_2_display_payload;
extern void *card_boot_empty_slot_display_payload;
extern SpritePartTexture card_dev_command_panel_sprite_commands[];
/* First texture command word for the left row (flags, code and two signed offsets). */
extern u32 card_dev_row_left_sprite_commands;
/* First texture command word for the right row (flags, code and two signed offsets). */
extern u32 card_dev_row_right_sprite_commands;
extern s32 card_dev_selected_slot_marker_commands[ ];
extern s32 card_dev_slot_option_sprite_commands;
extern s32 card_dev_selected_slot_sprite_commands;
extern s32 card_dev_title_layout_sprite_commands;
extern void *settings_controller_child_sprite_sources[3];
extern void *settings_effect_element_sprite_sources[10];
extern s16 settings_effect_element_radii[10];
extern s32 settings_effect_color_masks[10];


extern SpriteSourceEntry settings_phase_right_child_frames[];
extern SpriteSourceEntry settings_phase_left_child_frames[];
extern s32 settings_screen_title_text_pointer;
extern s32 settings_top_section_label_pointers;
extern s32 settings_top_choice_label_pointers;
extern s32 settings_volume_section_label_pointers[4];
extern s32 settings_volume_heading_label_pointers[2];
extern s32 settings_color_section_label_pointers;
extern s32 settings_color_channel_label_pointers[3];
extern s32 settings_footer_label_pointers[27];
extern u16 card_value_default_output_x[ ];
extern u16 card_value_flagged_output_x[ ];
extern u16 card_value_output_y_by_type[ ];
extern s32 dev_card_remaining_8k_blocks[2];

extern u8 D_80400000[ ];

/* Static objects supplied by the MAIN card server. */
extern struct CardDevBackgroundObject card_background_object;
/* The imported symbol declares the first 0x120 bytes of the static node.
 * init_card_sme_object clears 0x180 bytes starting at its body. */
typedef struct CardDevSmeObject {
    ObjectNodeHeader node;
    u8 body_prefix[0x100];
} CardDevSmeObject;
extern CardDevSmeObject card_sme_object;




extern u8 card_frame_pair_record_values[ ];
extern s32 card_selected_slot_label_source;
extern s32 card_dev_slot_option_text;
extern s16 card_slot_title_separator_text[ ];
extern s32 card_slot_details_text_source[ ];
extern s16 card_slot_extra_detail_suffix_text[ ];
extern s16 card_dev_play_time_separator_text[ ];
extern s16 card_slot_details_footer_source[ ];
extern u8 card_dev_low_blocks_top_message[ ];
extern u8 card_dev_low_blocks_bottom_message[ ];
extern u8 card_dev_remaining_saves_suffix_text[ ];
extern short card_dev_save_title_template[ ];
void D_80402F04(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct CardSaveOperationBody;
/* Installed address of finish_save_slot_check. */
void D_80405CB8(struct CardSaveOperationBody *operation);



void D_80407D90(struct CardChooserBody *menu);
void D_80407DB8(struct CardChooserBody *menu);

void D_80407F40(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct CardDevAllocatedObject;
extern void (*card_object_callbacks[])(struct CardDevAllocatedObject *object);
extern u8 card_dev_dialog_layouts[ ];
extern u8 D_80408ADD[ ] [ 4 ];
extern u8 D_80408ADE[ ];
extern u8 D_80408ADF[ ];
/* First packed word of the dialog link indices. The panel linker takes a separate entry limit. */
/* First pointer of the four row labels. */
extern u8 *card_dev_command_panel_row_label_pointers;
extern u8 card_dev_command_panel_template[];
/* First packed word of the slot window link indices. The panel linker takes a separate entry limit. */
extern u32 card_dev_slot_window_template;
/* First packed word of the background dialog link indices. The panel linker takes a separate entry limit. */
extern u32 card_background_dialog_template;
extern u8 card_background_border_packet_tag_bytes[ ];
extern const char *card_slot_extra_detail_prefix_strings[ ];
extern s32 card_slot_status_icon_payloads[ ];
extern u8 card_dev_slot_pair_row_mapping[ ] [ 2 ];
extern u8 card_dev_initial_slot_enabled_flags[ ];
extern u8 card_dev_initial_slot_selected_flags[ ];
/* First packed word of the slot row link indices. The panel linker takes a separate entry limit. */
extern u32 card_dev_slot_rows_template;
extern s32 card_dev_slot_panel_label_message;
extern short card_dev_save_header_template[ ];
extern void (*card_dev_chooser_status_callbacks[])(struct CardChooserBody *menu);
/* First texture command word for the left slot label (flags, code and two signed offsets). */
/* First texture command word for the right slot label (flags, code and two signed offsets). */
extern s32 card_slot_state_repeat_count[ ];
extern s32 card_last_polled_slot_state[ ];
extern s32 card_channel_state_repeat_count[ ];
extern s32 card_last_polled_channel_event[ ];
extern s32 dev_card_sw_done_event;
extern s32 dev_card_sw_error_event;
extern s32 dev_card_sw_timeout_event;
extern s32 dev_card_sw_new_event;
extern s32 dev_card_hw_done_event;
extern s32 dev_card_hw_error_event;
extern s32 dev_card_hw_timeout_event;
extern s32 dev_card_hw_new_event;
extern s32 card_selected_channel_store_alias[ ];
extern s32 card_stable_slot_state[ ];
extern s32 card_debounced_channel_flags[ ];
extern s32 card_dev_hardware_status;
extern ObjectNodeHeader card_message_object[];
extern u16 card_message_object_flags;
extern ObjectNodeHeader card_dev_options_object[];
extern u16 card_options_object_flags;
extern u8 card_dev_window_slot_objects[ ];
extern u8 card_dev_slot_object[ ];
extern u16 card_slot_object_flags;
extern u16 card_slot_screen_effect_flags;
extern u8 D_80410000[ ];
extern u8 D_804F281B[ ];
extern u8 D_805030EF[ ];
extern u8 attract_scene_index[ ];
extern s32 dev_card_directory_counts[ ];
s32 display_registration_tag(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 runtime_state_restore_requested;
extern u8 save_heading_chain_indices[];
extern u8 settings_palette_rect[8];


/* Imported data that no C file defines. */
/* Devkit card-server directory records at 0x80409290. The search routines
 * advance by 0x28 bytes; the remaining-block reader uses the size at 0x18. */
typedef struct DevCardDirectoryEntry {
    u8 name[0x18];
    s32 file_size;
    u8 reserved[0xC];
} DevCardDirectoryEntry;

extern DevCardDirectoryEntry dev_card_directory[];

extern u8 card_dialog_window_packet_tags[];
extern s32 card_background_fan_defaults[3];
extern s16 card_boot_alternate_slot_display_payload;
extern char card_boot_saved_slot_detail_blank_text[0x100];
extern u32 card_dev_slot_menu_entry_0_display_payload;
extern u32 card_dev_slot_menu_entry_1_display_payload;
extern u8 *card_dev_title_text_table[];
extern u32 card_dialog_template;
extern const char card_directory_search_wildcard[];
extern s32 card_save_description_fragment_3_alias;
extern const char card_slot_file_name_prefix[];

#endif
