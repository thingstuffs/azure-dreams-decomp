#include "frontend/settings/initialization.h"
#include "shared/game_state.h"
#include "shared/entity.h"
/* Settings-screen object creation and initialization, with a helper for copying two words. */
#include "modules/main_title_callbacks.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"
#include "frontend/settings.h"
#include "engine/effect/screen_fade.h"
#include "main/data.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/animation_tick_data.h"
#include "slus/card_selection_display_data.h"
#include "slus/saved_volume_scales_data.h"

typedef struct Sol9Copy8 {
    u8 bytes[8];
} Sol9Copy8;

/* Copies the Sol9Copy8 record to the destination; the size argument is unused. */
static inline void sol9_copy8(void *dst, const void *src, s32 ignored_size) {
    Sol9Copy8 *output = dst;
    const Sol9Copy8 *input = src;

    *output = *input;
    (void)ignored_size;
}


/* Initializes the settings screen palette, labels, panels, and sliders. */
void initialize_settings_screen(void) {
    SettingsInitializationFrame frame;
    s32 heading_x;
    s32 heading_y;
    s32 panel_x_fixed;
    s32 panel_y_fixed;
    s32 next_slider;
    s32 footer_text;
    s32 top_text;
    s32 choice_text;
    s32 middle_text;
    s32 choice_heading;
    s32 bottom_text;
    s32 channel_text;
    s32 next_channel;
    s32 second_level;
    s32 first_level;
    s32 palette_mask;
    s32 *levels;
    s32 descriptor_color;
    register s32 index;
    s32 item_index;
    s32 third_level;
    register ObjectNodeHeader *screen_object;
    SettingsScreenBody *settings;

    settings = NULL;
    sol9_copy8(&frame.rectangle, &settings_palette_rect, 8);
    first_level = 0x100;
    animation_tick_scale = 1;
    levels = volume_slider_levels;
    if (saved_sequence_volume_scale != 0x7FFF) {
        first_level = (s32) saved_sequence_volume_scale >> 7;
    }
    second_level = 0x100;
    levels[0] = first_level;
    if (saved_voice_gain_scale != 0x7FFF) {
        second_level = (s32) saved_voice_gain_scale >> 7;
    }
    third_level = 0x100;
    levels[1] = second_level;
    if (saved_cd_playback_volume_scale != 0x7FFF) {
        third_level = (s32) saved_cd_playback_volume_scale >> 7;
    }
    levels[2] = third_level;
    SD_Call(0x200);
    StoreImage(&frame.rectangle, (u32 *)frame.palette);
    DrawSync(0);
    index = 0xFF;
    palette_mask = ~0x7FFF;
    do {
        frame.palette[index] = frame.palette[index] | palette_mask;
        index -= 1;
    } while (index >= 0);
    LoadImage(&frame.rectangle, (u32 *)frame.palette);
    screen_object = allocate_flagged_object_node(0x11);
    if (screen_object != NULL) {
        screen_object->update_callback = handle_settings_menu_input;
        register_node(screen_object, build_settings_sprite_tiles);
        settings = NODE_BODY(screen_object);
        screen_object->position->y.w.i = 0xF0;
        settings->fade.param = 0x20;
        settings->shade = (s16) ((u8) GAME_STATE->options.draw_mode >> 5);
        index = 2;
        (*(s16 *)((u8 *)settings + 0xE)) = (u8)GAME_STATE->options.option_color;
        (*(s16 *)((u8 *)settings + 0x10)) = /* BYTES: Shifting the options color changes the green channel load (B20-188a). */
            ((const u8 *)&GAME_STATE->options.option_color)[1];
        /* BYTES: Shifting the options color changes the blue channel load (B20-189a). */
        settings->color_channels[2] = ((const u8 *)&GAME_STATE->options.option_color)[2];
        do {
            if (settings->color_channels[index] >= 0xFF) {
                settings->color_channels[index] = 0x100;
            }
            index -= 1;
        } while (index >= 0);
        if ((GAME_STATE->options.toggle_flags & 1) == 0) {
            settings->flags = (u16) (settings->flags | 2);
        } else {
            settings->flags = (u16) (settings->flags & 0xFFFD);
        }
    }
    render_screen_fade_decreasing_intensity(settings);
    panel_x_fixed = 0x400000;
    panel_y_fixed = 0xA00000;
    frame.position.x.v = panel_x_fixed;
    frame.position.y.v = panel_y_fixed;
    create_settings_sprite_object(&frame.position, remove_record_with_marked_owner, settings_screen_panel_sprite_source, settings);
    heading_x = 0x94;
    heading_y = 0x44;
    frame.position.x.w.i = heading_x;
    frame.position.y.w.i = heading_y;
    create_settings_sprite_object(&frame.position, set_output, &card_selection_display_data, settings);
    frame.label.y = 0xD0;
    frame.label.style = 1;
    frame.label.flags = 0;
    frame.label.font = 0x7C80;
    frame.label.color = 0x808080;
    index = 0x1A;
    frame.label.owner = settings;
    frame.label.state = 0;
    do {
        frame.label.x = index * 8 + 48;
        footer_text = settings_footer_label_pointers[index];
        frame.label.timer = index * 2 + 30;
        frame.label.text = footer_text;
        create_settings_color_effect(cycle_owner_effect_color, &frame.label);
        index -= 1;
    } while (index >= 0);
    frame.label.x = 0x74;
    frame.label.y = 0xC;
    frame.label.text = settings_screen_title_text_pointer;
    create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
    index = 0;
    frame.label.x = 0x20;
    do {
        frame.label.y = index * 0xC + 0x20;
        top_text = (&settings_top_section_label_pointers)[index];
        frame.label.text = top_text;
        create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
        index += 1;
    } while (index < 2);
    item_index = 0;
    frame.label.y -= 6;
    do {
        frame.label.selector = 0;
        frame.label.active = item_index;
        frame.label.x = item_index * 0x40 + 0xBE;
        choice_text = (&settings_top_choice_label_pointers)[item_index];
        frame.label.text = choice_text;
        create_settings_color_effect(update_settings_effect_color, &frame.label);
        item_index += 1;
    } while (item_index < 2);
    frame.label.x = 0x20;
    item_index = 3;
    do {
        frame.label.y = item_index * 0xC + 0x40;
        middle_text = settings_volume_section_label_pointers[item_index];
        frame.label.text = middle_text;
        create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
        item_index -= 1;
    } while (item_index >= 0);
    item_index = 1;
    do {
        frame.label.x = item_index * 0x40 + 0xBE;
        choice_heading = settings_volume_heading_label_pointers[item_index];
        frame.label.text = choice_heading;
        create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
        item_index -= 1;
    } while (item_index >= 0);
    frame.label.x = 0x20;
    item_index = 0;
    do {
        frame.label.y = item_index * 0xC + 0x78;
        bottom_text = (&settings_color_section_label_pointers)[item_index];
        frame.label.text = bottom_text;
        create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
        item_index += 1;
    } while (item_index < 2);
    frame.label.x = 0xB2;
    item_index = 2;
    do {
        frame.label.y = item_index * 0xC + 0x7E;
        channel_text = settings_color_channel_label_pointers[item_index];
        frame.label.text = channel_text;
        create_settings_color_effect(remove_effect_with_marked_owner, &frame.label);
        item_index -= 1;
    } while (item_index >= 0);
    frame.panel.panel.x = 0x1C;
    frame.panel.panel.width = 0x100;
    frame.panel.panel.blend_mode = 2;
    frame.panel.panel.flags = 1;
    descriptor_color = 0x202020;
    frame.panel.panel.color = descriptor_color;
    frame.panel.flags = 0;
    frame.panel.owner = settings;
    frame.panel.panel.height = 0x1C;
    frame.panel.panel.y = 0x1C;
    create_settings_value_entry(remove_value_entry_with_marked_source, &frame.panel);
    frame.panel.panel.height = 0x34;
    frame.panel.panel.y = 0x3C;
    create_settings_value_entry(remove_value_entry_with_marked_source, &frame.panel);
    frame.panel.panel.height = 0x2E;
    frame.panel.panel.y = 0x74;
    create_settings_value_entry(remove_value_entry_with_marked_source, &frame.panel);
    frame.panel.panel.x = 0x20;
    frame.panel.panel.y = 0xA6;
    frame.panel.panel.width = 0x40;
    frame.panel.panel.height = 0x18;
    create_settings_value_entry(update_packed_color_entry, &frame.panel);
    frame.panel.panel.x = 0xCA;
    frame.panel.panel.height = 8;
    frame.panel.panel.width = 0x40;
    frame.panel.panel.flags = 0;
    frame.panel.index = 2;
    do {
        frame.panel.panel.color = 0xFF << (frame.panel.index * 8);
        frame.panel.panel.y = (frame.panel.index * 0xC) + 0x7E;
        create_settings_value_entry(update_color_channel_entry, &frame.panel);
        next_channel = frame.panel.index - 1;
        frame.panel.index = next_channel;
    } while (next_channel >= 0);
    frame.panel.panel.height = 8;
    frame.panel.panel.color = 0xFFFFFF;
    frame.panel.panel.blend_mode = 0;
    frame.panel.panel.flags = 0;
    frame.panel.index = 2;
    do {
        frame.panel.panel.y = ((frame.panel.index + 1) * 0xC) + 0x40;
        create_settings_value_entry(update_volume_slider_entry, &frame.panel);
        next_slider = frame.panel.index - 1;
        frame.panel.index = next_slider;
    } while (next_slider >= 0);
}
