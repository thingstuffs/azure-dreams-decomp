#include "town/minigame/object_setup.h"
#include "town/paired_indicators.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "town/minigame.h"

/* Create two indicators for a slot pay line and blink them on a win. Ease them toward the line when the bet
 * qualifies or back to rest otherwise. */
void update_slot_pay_line_indicators(PairedIndicators *indicators, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite) {
    s16 second_pos;
    s32 abs_rest_distance;
    ObjectNodeHeader *child_obj;
    IndicatorChild *child_state;
    SpriteFrameState *sprite;
    s32 child_index;

    switch (indicators->state) {
    case PAY_LINE_SETUP:
        indicators->second.vx = 1040;
        indicators->first.vx = 832;
        indicators->second.vy = 840;
        indicators->first.vy = 840;
        indicators->second.vz = -96;
        indicators->first.vz = -96;

        switch (indicators->pay_line) {
        case PAY_LINE_MIDDLE:
            indicators->second_target_z = -96;
            indicators->first_target_z = -96;
            break;
        case PAY_LINE_UPPER:
            indicators->second_target_z = -152;
            indicators->first_target_z = -152;
            break;
        case PAY_LINE_LOWER:
            indicators->second_target_z = -48;
            indicators->first_target_z = -48;
            break;
        case PAY_LINE_FIRST_HIGH:
            indicators->first_target_z = -176;
            indicators->second_target_z = -16;
            break;
        case PAY_LINE_SECOND_HIGH:
            indicators->first_target_z = -16;
            indicators->second_target_z = -176;
        }

        for (child_index = PAY_LINE_LOW_X; child_index >= PAY_LINE_HIGH_X; child_index--) {
            child_obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (child_obj != NULL) {
                child_state = NODE_BODY(child_obj);
                child_obj->update_callback = update_slot_pay_line_indicator_sprite;
                register_node(child_obj, project_sprite_chain);
                sprite = child_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE / 2;
                sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->source = minigame_paired_indicator_sprite_source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
                child_state->source = indicators;
                child_state->use_first = child_index;
            }
        }
        indicators->state = PAY_LINE_UPDATE;
        break;

    case PAY_LINE_UPDATE:
        break;

    default:
        return;
    }

    indicators->blink_ticks++;
    if (((indicators->blink_ticks >> 2) & 1) != 0) {
        if ((indicators->owner->win_flags & indicator_blink_flag_masks[indicators->pay_line]) != 0) {
            indicators->blink_color = PAY_LINE_BLACK;
        } else {
            indicators->blink_color = COLOR_WHITE;
        }
    } else {
        indicators->blink_color = COLOR_WHITE;
    }
    if (indicators->owner->bet >= indicators->minimum_bet) {
        s32 first_step = (indicators->first_target_z - indicators->first.vz) >> 1;
        s32 second_step = (indicators->second_target_z - indicators->second.vz) >> 1;

        indicators->first.vz += first_step;
        indicators->second.vz += second_step;
        indicators->flags &= ~INDICATORS_HIDDEN;
        return;
    }

    indicators->first.vz += (-96 - indicators->first.vz) >> 1;
    second_pos = (u16)indicators->second.vz + ((-96 - indicators->second.vz) >> 1);
    indicators->second.vz = second_pos;
    abs_rest_distance = abs(second_pos + 96);
    if (abs_rest_distance < 2) {
        indicators->flags |= INDICATORS_HIDDEN;
    }
}
