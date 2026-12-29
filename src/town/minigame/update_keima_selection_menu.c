#include "script_symbols.h"
#include "town/minigame/keima.h"
#include "town/minigame/state.h"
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
#include "script_symbols.h"
#include "engine/text.h"

enum { KEIMA_BET_OPTIONS = 6 };


/* The betting menu prices each ticket in units of town_money. */
enum KeimaTicket {
    KEIMA_TICKET_PRICE = 100, /* Charge or refund this amount per ticket and use it as the payout base */
};

/* KeimaSelectionMenu.selection indexes the six possible pairs of runners. */
enum KeimaBetOption {
    KEIMA_LAST_OPTION = 5, /* Stop the cursor at the final pair and start laying out the labels there */
};

/* Sells race tickets: one of six pairs, then 1 to 10 tickets at 100 each. Giving up returns the money; confirming
 * stores the pair and the possible payout. */
void update_race_track_bet_menu(KeimaSelectionMenu *menu)
{
    TextGlyphBody text_record;
    MenuLineBody panel_record;
    KeimaOptionLabels options = race_track_pair_bet_option_labels;
    u16 pair_masks[6] = { 3, 5, 9, 6, 10, 12 };
    KeimaFactorPair factor_indices[KEIMA_BET_OPTIONS] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 }, { 2, 3 } };
    s32 option_index;
    TextGlyphBody *label;
    GameWork *input;

    input = &g_game_work;

    if (test_resident_bit(F_sbs10_pad24) != 0) {
        menu->state = KEIMA_MENU_CLOSE;
    }
    return_zero_variadic(race_track_step_format, menu->state);

    switch (menu->state) {
    case KEIMA_MENU_OPEN:
        if (test_resident_bit(F_sbs10_pad26) != 0)
            return;
        panel_record.panel.x = 0xC8;
        panel_record.panel.y = 0x10;
        panel_record.panel.width = 0x38;
        panel_record.panel.height = 0x58;
        panel_record.panel.blend_mode = BLEND_RATE_SUBTRACT;
        panel_record.panel.flags = MENU_LINE_SEMI_TRANS;
        panel_record.panel.color = 0x606060;
        panel_record.state = 0;
        panel_record.owner = menu;
        func_8002025C(fade_keima_panel_when_menu_closes, &panel_record);

        panel_record.panel.x = 0xCA;
        panel_record.panel.y = 0x1E;
        panel_record.panel.width = 0x34;
        panel_record.panel.height = 0x0C;
        panel_record.panel.blend_mode = BLEND_RATE_HALF;
        panel_record.panel.flags = MENU_LINE_SEMI_TRANS;
        panel_record.panel.color = 0xB0B0B0;
        panel_record.state = 0;
        panel_record.owner = menu;
        func_8002025C(update_tile_row_position, &panel_record);

        text_record.x = 0xCC;
        text_record.y = 0x14;
        text_record.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
        text_record.blend_mode = BLEND_RATE_ADD_QUARTER;
        text_record.flags = 0;
        text_record.color = COLOR_NEUTRAL;
        text_record.text = race_track_ticket_label;
        text_record.state = 0;
        text_record.owner = menu;
        func_800201C8(remove_race_track_menu_text_on_close, &text_record);

        option_index = KEIMA_LAST_OPTION;
        label = &text_record;
        text_record.x = 0xDC;
        while (option_index >= 0) {
            text_record.y = option_index * 12 + 0x20;
            text_record.text = options.labels[option_index];
            func_800201C8(remove_race_track_menu_text_on_close, label);
            option_index--;
        }
        menu->state++;
        menu->timer = 0;
        return;
    case KEIMA_MENU_CHOOSE_BET:
        if ((input->controller.pressed & PAD_UP) &&
            (menu->selection > 0)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selection--;
        } else if ((input->controller.pressed & PAD_DOWN) &&
                   (menu->selection < KEIMA_LAST_OPTION)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selection++;
        }
        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            set_resident_bit(F_sbs10_pad26); /* also set when a choice is confirmed */
            set_resident_bit(F_sbs10_pad27); /* the choice was given up */
            menu->state = KEIMA_MENU_CLOSE;
            return;
        }
        if (input->controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            menu->quantity = 1;
            GAME_STATE->town_money -= KEIMA_TICKET_PRICE;
            keima_selection_mask = pair_masks[menu->selection];
            set_resident_bit(F_sbs10_pad26);
            keima_panel_object = create_floating_number_widget(0, -0x48, -0x28);
            menu->timer = -1;
            menu->state++;
            return;
        }
        return;
    case KEIMA_MENU_WAIT_SCRIPT:
        if (menu->timer > 0) {
            menu->timer--;
        }
        if (test_resident_bit(F_sbs10_pad26) != 0)
            return;
        if (menu->timer > 0)
            return;
        if (menu->timer < 0) {
            menu->timer = 0x10;
        }
        menu->state++;
        return;
    case KEIMA_MENU_CHOOSE_AMOUNT:
        if (menu->timer > 0) {
            menu->timer--;
            return;
        }
        if ((input->controller.held & PAD_RIGHT) &&
            (menu->quantity < 10) &&
            (GAME_STATE->town_money >= KEIMA_TICKET_PRICE)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(F_sbs10_pad26);
            set_resident_bit(F_sbs10_pad28); /* one ticket more */
            menu->quantity++;
            GAME_STATE->town_money -= KEIMA_TICKET_PRICE;
            menu->timer = 0x10;
            menu->state--;
            return;
        }
        if ((input->controller.held & PAD_LEFT) &&
            (menu->quantity >= 2)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(F_sbs10_pad26);
            set_resident_bit(F_sbs10_pad29); /* one ticket less */
            menu->quantity--;
            GAME_STATE->town_money += KEIMA_TICKET_PRICE;
            menu->timer = 0x10;
            menu->state--;
            return;
        }
        if (input->controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            keima_payout_remaining = menu->quantity * keima_payout_factors[factor_indices[menu->selection].first]
                * keima_payout_factors[factor_indices[menu->selection].second] * KEIMA_TICKET_PRICE;
            keima_selection_mask = pair_masks[menu->selection];
            set_resident_bit(F_sbs10_pad26);
            set_advance_inner_value_callback(keima_panel_object);
            menu->state = KEIMA_MENU_CLOSE;
        }
        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            GAME_STATE->town_money += menu->quantity * KEIMA_TICKET_PRICE;
            set_advance_inner_value_callback(keima_panel_object);
            set_resident_bit(F_sbs10_pad26);
            set_resident_bit(F_sbs10_pad27); /* the choice was given up */
            menu->state = KEIMA_MENU_BACK;
            return;
        }
        return;
    case KEIMA_MENU_CLOSE:
        menu->flags |= KEIMA_MENU_DISMISS;
        set_resident_bit(F_sbs10_pad24); /* the menu is done */
        menu->state++;
        return;
    case KEIMA_MENU_REMOVE:
        NODE_MARK_REMOVE(menu);
        return;
    case KEIMA_MENU_BACK:
        if (test_resident_bit(F_sbs10_pad26) == 0) {
            menu->state = KEIMA_MENU_CHOOSE_BET;
            return;
        }
        return;
    default:
        return;
    }
}
