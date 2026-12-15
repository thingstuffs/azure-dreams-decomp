#include "town/minigame/keima.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "town/minigame/payout_data.h"
#include "town/minigame/keima_selection_mask_data.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "engine/runtime.h"
#include "town/data.h"
#include "shared/game_state.h"
#include "slus.h"
#include "shared/object_node.h"
#include "town/shop/object.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"

typedef struct {
    u16 value[6];
} __attribute__((packed)) HalfTable0C;

extern HalfTable0C race_track_pair_bet_masks;
extern u8 D_800203D8[];
extern u8 race_selection_second_panel_data[];
extern s32 town_money;

extern void return_zero_variadic(void *, s32);
extern ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y);

/* Updates the selection menu, quantity, payment, and closing state. */
void update_race_track_selection_menu(KeimaSelectionMenu *menu)
{
    KeimaSelectionMenu *entity = menu;
    TownTextSpriteInit text_record;
    SceneTileObject panel_record;
    KeimaOptionLabels options = race_track_pair_bet_option_labels;
    HalfTable0C option_ids = race_track_pair_bet_masks;
    KeimaFactorTable factor_pairs = race_track_pair_bet_factor_indices;
    s32 option_index;
    s32 total_factor;
    s32 scaled_quantity;
    s32 second_factor;
    TownTextSpriteInit *label;
    s32 first_factor;
    s16 *prices;
    s32 quantity;
    s32 state;
    GameWork *input;
    s32 text_color;

    input = &g_game_work;

    if (test_resident_bit(0x590) != 0) {
        entity->state = 0x100;
    }
    return_zero_variadic(race_track_step_format, entity->state);

    state = entity->state;
    switch (state) {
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
        panel_record.linked = entity;
        func_8002025C(D_800203D8, &panel_record);

        panel_record.panel.x = 0xCA;
        panel_record.panel.y = 0x1E;
        panel_record.panel.width = 0x34;
        panel_record.panel.height = 0x0C;
        panel_record.panel.blend_mode = 0;
        panel_record.panel.flags = 1;
        panel_record.panel.color = 0xB0B0B0;
        panel_record.state = 0;
        panel_record.linked = entity;
        func_8002025C(race_selection_second_panel_data, &panel_record);

        text_color = 0x808080;
        text_record.x = 0xCC;
        text_record.y = 0x14;
        text_record.clut = 0x7C80;
        text_record.blend_mode = 3;
        text_record.flags = 0;
        text_record.color = text_color;
        text_record.text = race_track_ticket_label;
        text_record.state = 0;
        text_record.owner = entity;
        func_800201C8(betting_ticket_text, &text_record);

        option_index = 5;
        label = &text_record;
        text_record.x = 0xDC;
        do {
            text_record.y = option_index * 12 + 0x20;
            text_record.text = options.labels[option_index];
            func_800201C8(betting_ticket_text, label);
            option_index--;
        } while (option_index >= 0);
        entity->state = (u16)entity->state + 1;
        entity->timer = 0;
        return;
    case 1:
        if (((input->pressed_buttons) & 0x1000) &&
            (entity->selection > 0)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            entity->selection = (u16)entity->selection - 1;
        } else if (((input->pressed_buttons) & 0x4000) &&
                   (entity->selection < 5)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            entity->selection = (u16)entity->selection + 1;
        }
        if ((input->pressed_buttons) & 0x20) {
            SD_Call(AUDIO_CANCEL);
            set_resident_bit(0x592);
            set_resident_bit(0x593);
            entity->state = 0x100;
            return;
        }
        if ((input->pressed_buttons) & 0x40) {
            s32 *money = &town_money;

            s16 *quantity_field = &entity->quantity;
            s16 *selection_field = &entity->selection;

            SD_Call(AUDIO_MENU_CONFIRM);
            *quantity_field = 1;
            *money -= 100;
            keima_selection_mask = option_ids.value[*selection_field];
            set_resident_bit(0x592);
            keima_panel_object = create_floating_number_widget(0, -0x48, -0x28);
            entity->timer = -1;
            entity->state = (u16)entity->state + 1;
            return;
        }
        return;
    case 2:
        if (entity->timer > 0) {
            entity->timer = (u16)entity->timer - 1;
        }
        if (test_resident_bit(0x592) != 0)
            return;
        if (entity->timer > 0)
            return;
        if (entity->timer < 0) {
            entity->timer = 0x10;
        }
        entity->state = (u16)entity->state + 1;
        return;
    case 3:
        if (entity->timer > 0) {
            entity->timer = (u16)entity->timer - 1;
            return;
        }
        if ((input->buttons & 0x2000) &&
            (entity->quantity < 10) &&
            ((u32)GAME_STATE->town_money >= 100U)) {
            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(0x592);
            set_resident_bit(0x594);
            entity->quantity = (u16)entity->quantity + 1;
            do {
            } while (0);
            GAME_STATE->town_money -= 100;
            entity->timer = 0x10;
            entity->state = (u16)entity->state - 1;
            return;
        }
        if ((input->buttons & 0x8000) &&
            (entity->quantity >= 2)) {
            s32 *money = &town_money;

            SD_Call(AUDIO_CURSOR_MOVE);
            set_resident_bit(0x592);
            set_resident_bit(0x595);
            entity->quantity = (u16)entity->quantity - 1;
            do {
            } while (0);
            *money += 100;
            entity->timer = 0x10;
            entity->state = (u16)entity->state - 1;
            return;
        }
        if ((input->pressed_buttons) & 0x40) {
            KeimaFactorPair *selected_pair;

            do {
                SD_Call(AUDIO_MENU_CONFIRM);
                selected_pair = factor_pairs.pair;
            } while (0);
            prices = keima_payout_factors;
            selected_pair += entity->selection;
            first_factor = prices[selected_pair->first];
            quantity = entity->quantity;
            scaled_quantity = quantity * (s16)first_factor;
            second_factor = prices[selected_pair->second];
            total_factor = scaled_quantity * second_factor;
            keima_payout_remaining = total_factor * 100;
            keima_selection_mask = option_ids.value[entity->selection];
            set_resident_bit(0x592);
            set_advance_inner_value_callback(keima_panel_object);
            entity->state = 0x100;
        }
        if ((input->pressed_buttons) & 0x20) {
            SD_Call(AUDIO_CANCEL);
            GAME_STATE->town_money += entity->quantity * 100;
            set_advance_inner_value_callback(keima_panel_object);
            set_resident_bit(0x592);
            set_resident_bit(0x593);
            entity->state = 0x200;
            return;
        }
        return;
    case 0x100:
        entity->flags |= 0x8000;
        set_resident_bit(0x590);
        entity->state = (u16)entity->state + 1;
        return;
    case 0x101:
    {
        ObjectFlagBlock *global_flags = &object_flag_block;

        NODE_HEADER(entity)->flags |= 0x8000;
        global_flags->flags |= 0x8000;
    }
        return;
    case 0x200:
        if (test_resident_bit(0x592) == 0) {
            entity->state = 1;
            return;
        }
        return;
    default:
        return;
    }
}
