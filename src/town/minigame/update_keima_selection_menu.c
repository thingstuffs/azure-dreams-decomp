#include "town/minigame/keima.h"
#include "shared/audio_commands.h"
#include "common.h"

/* Stakes debit town_money. The race result is paid from keima_payout_remaining. */
#include "town/minigame/payout_data.h"
#include "town/minigame/keima_selection_mask_data.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "engine/runtime.h"
#include "town/data.h"
#include "shared/game_state.h"
#include "slus.h"
#include "town/shop/display_objects.h"
#include "town/shop/object.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"
#include "slus/utility_hooks.h"
#include "shared/pad_state.h"


/* Updates the selection menu, quantity, payment, and closing state. */
void update_race_track_selection_menu(KeimaSelectionMenu *menu)
{
    TownTextSpriteInit text_record;
    SceneTileObject panel_record;
    KeimaOptionLabels options = race_track_pair_bet_option_labels;
    KeimaPairBetMasks option_ids = race_track_pair_bet_masks;
    KeimaFactorTable factor_pairs = race_track_pair_bet_factor_indices;
    s32 option_index;
    s32 total_factor;
    s32 scaled_quantity;
    s32 second_factor;
    TownTextSpriteInit *label;
    s32 first_factor;
    s16 *prices;
    GameWork *input;

    input = &g_game_work;

    if (test_resident_bit(0x590) != 0) {
        menu->state = 0x100;
    }
    return_zero_variadic(race_track_step_format, menu->state);

    switch (menu->state) {
    case 0:
        if (test_resident_bit(0x592) != 0)
            return;
        panel_record.panel.x = 0xC8;
        panel_record.panel.y = 0x10;
        panel_record.panel.width = 0x38;
        panel_record.panel.height = 0x58;
        panel_record.panel.blend_mode = 2;
        panel_record.panel.flags = 1;
        panel_record.panel.color = 0x606060;
        panel_record.state = 0;
        panel_record.linked = menu;
        func_8002025C(D_800203D8, &panel_record);

        panel_record.panel.x = 0xCA;
        panel_record.panel.y = 0x1E;
        panel_record.panel.width = 0x34;
        panel_record.panel.height = 0x0C;
        panel_record.panel.blend_mode = 0;
        panel_record.panel.flags = 1;
        panel_record.panel.color = 0xB0B0B0;
        panel_record.state = 0;
        panel_record.linked = menu;
        func_8002025C(race_selection_second_panel_data, &panel_record);

        text_record.x = 0xCC;
        text_record.y = 0x14;
        text_record.clut = 0x7C80;
        text_record.blend_mode = 3;
        text_record.flags = 0;
        text_record.color = 0x808080;
        text_record.text = race_track_ticket_label;
        text_record.state = 0;
        text_record.owner = menu;
        func_800201C8(betting_ticket_text, &text_record);

        option_index = 5;
        label = &text_record;
        text_record.x = 0xDC;
        while (option_index >= 0) {
            text_record.y = option_index * 12 + 0x20;
            text_record.text = options.labels[option_index];
            func_800201C8(betting_ticket_text, label);
            option_index--;
        }
        menu->state++;
        menu->timer = 0;
        return;
    case 1:
        if ((input->pressed_buttons & PAD_UP) &&
            (menu->selection > 0)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selection--;
        } else if ((input->pressed_buttons & PAD_DOWN) &&
                   (menu->selection < 5)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selection++;
        }
        if (input->pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            set_resident_bit(0x592);
            set_resident_bit(0x593);
            menu->state = 0x100;
            return;
        }
        if (input->pressed_buttons & PAD_CROSS) {
            s32 *money = &town_money;

            s16 *quantity_field = &menu->quantity;
            s16 *selection_field = &menu->selection;

            SD_Call(AUDIO_MENU_CONFIRM);
            *quantity_field = 1;
            *money -= 100;
            keima_selection_mask = option_ids.value[*selection_field];
            set_resident_bit(0x592);
            keima_panel_object = create_floating_number_widget(0, -0x48, -0x28);
            menu->timer = -1;
            menu->state++;
            return;
        }
        return;
    case 2:
        if (menu->timer > 0) {
            menu->timer--;
        }
        if (test_resident_bit(0x592) != 0)
            return;
        if (menu->timer > 0)
            return;
        if (menu->timer < 0) {
            menu->timer = 0x10;
        }
        menu->state++;
        return;
    case 3:
        if (menu->timer > 0) {
            menu->timer--;
            return;
        }
        if ((input->buttons & PAD_RIGHT) &&
            (menu->quantity < 10) &&
            ((u32)GAME_STATE->town_money >= 100U)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(0x592);
            set_resident_bit(0x594);
            menu->quantity++;
            do {
            } while (0);
            GAME_STATE->town_money -= 100;
            menu->timer = 0x10;
            menu->state--;
            return;
        }
        if ((input->buttons & PAD_LEFT) &&
            (menu->quantity >= 2)) {
            s32 *money = &town_money;

            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(0x592);
            set_resident_bit(0x595);
            menu->quantity--;
            do {
            } while (0);
            *money += 100;
            menu->timer = 0x10;
            menu->state--;
            return;
        }
        if (input->pressed_buttons & PAD_CROSS) {
            KeimaFactorPair *selected_pair;

            do {
                SD_Call(AUDIO_MENU_CONFIRM);
                selected_pair = factor_pairs.pair;
            } while (0);
            prices = keima_payout_factors;
            selected_pair += menu->selection;
            first_factor = prices[selected_pair->first];
            scaled_quantity = menu->quantity * (s16)first_factor;
            second_factor = prices[selected_pair->second];
            total_factor = scaled_quantity * second_factor;
            keima_payout_remaining = total_factor * 100;
            keima_selection_mask = option_ids.value[menu->selection];
            set_resident_bit(0x592);
            set_advance_inner_value_callback(keima_panel_object);
            menu->state = 0x100;
        }
        if (input->pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            GAME_STATE->town_money += menu->quantity * 100;
            set_advance_inner_value_callback(keima_panel_object);
            set_resident_bit(0x592);
            set_resident_bit(0x593);
            menu->state = 0x200;
            return;
        }
        return;
    case 0x100:
        menu->flags |= 0x8000;
        set_resident_bit(0x590);
        menu->state++;
        return;
    case 0x101:
        NODE_MARK_REMOVE(menu);
        return;
    case 0x200:
        if (test_resident_bit(0x592) == 0) {
            menu->state = 1;
            return;
        }
        return;
    default:
        return;
    }
}
