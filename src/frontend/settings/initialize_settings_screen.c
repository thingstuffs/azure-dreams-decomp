#include "frontend/settings/initialization.h"
#include "shared/game_state.h"
#include "shared/entity.h"
/* Settings-screen object creation and initialization, with a helper for copying two words. */
#include "frontend/settings/title_and_settings_callbacks.h"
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
#include "frontend/card.h"
#include "engine/text.h"

#define SETTINGS_TOP_CHOICES 2
#define SETTINGS_TOP_LINES 2
#define SETTINGS_COLOR_LINES 2

/* The palette rectangle in the settings data has no alignment. */
static inline void copy_rectangle(RECT *output, const void *input) {
    __builtin_memcpy(output, input, sizeof(RECT));
}

/* The saved maximum represents the right endpoint, one step past 255. */
#define SETTINGS_VOLUME_LEVEL(scale) \
    ((scale) != VOLUME_SCALE_UNITY ? (scale) >> 7 : SETTINGS_SLIDER_MAX)

static __inline__ void add_settings_label(SettingsLabelTemplate *label, u8 *text) {
    label->text = text;
    create_settings_color_effect(remove_effect_with_marked_owner, label);
}

#define ADD_SETTINGS_PANEL(entry, top, height_px)                                      \
    {                                                                                  \
        (entry).panel.height = (height_px);                                            \
        (entry).panel.y = (top);                                                       \
        create_settings_value_entry(remove_value_entry_with_marked_source, &(entry));  \
    }

/* Initializes the settings screen palette, labels, panels, and sliders. */
void create_settings_screen(void) {
    SettingsInitializationFrame frame;
    s32 palette_mask;
    s32 *levels;
    s32 index;
    s32 item_index;
    ObjectNodeHeader *screen_object;
    SettingsScreenBody *settings;

    settings = NULL;
    copy_rectangle(&frame.rectangle, settings_palette_rect);
    animation_tick_scale = ANIMATION_ONE_FIELD;
    levels = volume_slider_levels;
    levels[SLIDER_SEQUENCE] = SETTINGS_VOLUME_LEVEL(saved_sequence_volume_scale);
    levels[SLIDER_EFFECTS] = SETTINGS_VOLUME_LEVEL(saved_voice_gain_scale);
    levels[SLIDER_CD] = SETTINGS_VOLUME_LEVEL(saved_cd_playback_volume_scale);
    SD_Call(AUDIO_PLAY_SEQUENCE);
    StoreImage(&frame.rectangle, (u32 *)frame.palette);
    DrawSync(GPU_SYNC_WAIT);
    index = 0xFF;
    palette_mask = ~0x7FFF;
    while (index >= 0) {
        frame.palette[index] |= palette_mask;
        index -= 1;
    }
    LoadImage(&frame.rectangle, (u32 *)frame.palette);
    screen_object = alloc_flagged_object_node(NODE_WITH_PLAIN_SPRITE);
    if (screen_object != NULL) {
        screen_object->update_callback = handle_settings_menu_input;
        register_node(screen_object, build_settings_sprite_tiles);
        settings = NODE_BODY(screen_object);
        screen_object->position->y.w.i = 240;
        settings->fade.duration = 32;
        settings->blend_mode = GAME_STATE->options.draw_mode >> TPAGE_BLEND_SHIFT;
        index = CHANNEL_BLUE;
        settings->color_channels[CHANNEL_RED] = GAME_STATE->options.option_color & 0xFF;
        settings->color_channels[CHANNEL_GREEN] = (GAME_STATE->options.option_color >> 8) & 0xFF;
        settings->color_channels[CHANNEL_BLUE] = (GAME_STATE->options.option_color >> 16) & 0xFF;
        do {
            if (settings->color_channels[index] >= COLOR_CHANNEL_MAX) {
                settings->color_channels[index] = SETTINGS_SLIDER_MAX;
            }
            index -= 1;
        } while (index >= 0);
        if ((GAME_STATE->options.toggle_flags & OPTION_PROTECT_PARTY) == 0) {
            settings->flags |= SETTINGS_ALLOW_PARTY_ATTACK;
        } else {
            settings->flags &= 0xFFFD;
        }
    }
    draw_screen_fade_decreasing_intensity(&settings->fade);
    frame.position.x.v = 64 << 16;
    frame.position.y.v = 160 << 16;
    create_settings_sprite_object(&frame.position, remove_record_with_marked_owner, settings_screen_panel_sprite_source,
                                  settings);
    frame.position.x.w.i = 148;
    frame.position.y.w.i = 68;
    create_settings_sprite_object(&frame.position, set_value_output_position, menu_right_marker_commands, settings);
    frame.label.y = 208;
    frame.label.blend_mode = BLEND_RATE_ADD;
    frame.label.flags = 0;
    frame.label.clut = GLYPH_BASE_CLUT;
    frame.label.color = COLOR_NEUTRAL;
    frame.label.owner = settings;
    frame.label.state = LABEL_HOLD_NEUTRAL;
    for (index = 0x1A; index >= 0; index--) {
        frame.label.x = index * 8 + 48;
        frame.label.text = settings_footer_label_pointers[index];
        frame.label.timer = index * 2 + 30;
        create_settings_color_effect(update_settings_color_cycle, &frame.label);
    }
    frame.label.x = 116;
    frame.label.y = 12;
    add_settings_label(&frame.label, settings_screen_title_text_pointer);
    frame.label.x = 32;
    for (index = 0; index < SETTINGS_TOP_LINES; index++) {
        frame.label.y = index * 12 + 32;
        add_settings_label(&frame.label, settings_top_section_label_pointers[index]);
    }
    frame.label.y -= 6;
    for (item_index = 0; item_index < SETTINGS_TOP_CHOICES; item_index++) {
        frame.label.flag_mask_index = 0;
        frame.label.choice_index = item_index;
        frame.label.x = item_index * 64 + 190;
        frame.label.text = settings_top_choice_label_pointers[item_index];
        create_settings_color_effect(update_settings_effect_color, &frame.label);
    }
    frame.label.x = 32;
    for (item_index = 3; item_index >= 0; item_index--) {
        frame.label.y = item_index * 12 + 64;
        add_settings_label(&frame.label, settings_volume_section_label_pointers[item_index]);
    }
    for (item_index = 1; item_index >= 0; item_index--) {
        frame.label.x = item_index * 64 + 190;
        add_settings_label(&frame.label, settings_volume_heading_label_pointers[item_index]);
    }
    frame.label.x = 32;
    for (item_index = 0; item_index < SETTINGS_COLOR_LINES; item_index++) {
        frame.label.y = item_index * 12 + 120;
        add_settings_label(&frame.label, settings_color_section_label_pointers[item_index]);
    }
    frame.label.x = 178;
    for (item_index = CHANNEL_BLUE; item_index >= 0; item_index--) {
        frame.label.y = item_index * 12 + 126;
        add_settings_label(&frame.label, settings_color_channel_label_pointers[item_index]);
    }
    frame.panel.panel.x = 28;
    frame.panel.panel.width = 256;
    frame.panel.panel.blend_mode = BLEND_RATE_SUBTRACT;
    frame.panel.panel.flags = MENU_LINE_SEMI_TRANS;
    frame.panel.panel.color = 0x202020;
    frame.panel.flags = 0;
    frame.panel.owner = settings;
    ADD_SETTINGS_PANEL(frame.panel, 28, 28);
    ADD_SETTINGS_PANEL(frame.panel, 60, 52);
    ADD_SETTINGS_PANEL(frame.panel, 116, 46);
    frame.panel.panel.x = 32;
    frame.panel.panel.y = 166;
    frame.panel.panel.width = 64;
    frame.panel.panel.height = 24;
    create_settings_value_entry(update_packed_color_entry, &frame.panel);
    frame.panel.panel.x = 202;
    frame.panel.panel.height = 8;
    frame.panel.panel.width = 64;
    frame.panel.panel.flags = 0;
    frame.panel.slider_index = CHANNEL_BLUE;
    do {
        frame.panel.panel.color = COLOR_CHANNEL_MAX << (frame.panel.slider_index * 8);
        frame.panel.panel.y = (frame.panel.slider_index * 12) + 126;
        create_settings_value_entry(update_color_channel_entry, &frame.panel);
    } while (--frame.panel.slider_index >= 0);
    frame.panel.panel.height = 8;
    frame.panel.panel.color = COLOR_WHITE;
    frame.panel.panel.blend_mode = BLEND_RATE_HALF;
    frame.panel.panel.flags = 0;
    frame.panel.slider_index = SLIDER_CD;
    do {
        frame.panel.panel.y = ((frame.panel.slider_index + 1) * 12) + 64;
        create_settings_value_entry(update_volume_slider_entry, &frame.panel);
    } while (--frame.panel.slider_index >= 0);
}
