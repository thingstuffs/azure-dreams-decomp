#include "town/minigame/object_setup.h"
#include "town/paired_indicators.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "town/minigame.h"

/* Initialize two child objects, blink their color, and ease their positions toward active or resting targets. */
void update_minigame_child_positions(PairedIndicators *indicators, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite) {
    s16 second_pos;
    s32 abs_rest_distance;
    ObjectNodeHeader *child_obj;
    IndicatorChild *child_state;
    s32 kind;
    SpriteFrameState *sprite;
    s32 mask_index;
    s32 color;
    s32 child_index;

    switch (indicators->state) {
    case 0:
        indicators->second_x = 0x410;
        indicators->first_x = 0x340;
        indicators->second_y = 0x348;
        indicators->first_y = 0x348;
        indicators->second_z = -0x60;
        indicators->first_z = -0x60;

        kind = indicators->kind;
        switch (kind) {
        case 0:
            indicators->second_target_z = -0x60;
            indicators->first_target_z = -0x60;
            break;
        case 1:
            indicators->second_target_z = -0x98;
            indicators->first_target_z = -0x98;
            break;
        case 2:
            indicators->second_target_z = -0x30;
            indicators->first_target_z = -0x30;
            break;
        case 3:
            indicators->first_target_z = -0xB0;
            indicators->second_target_z = -0x10;
            break;
        case 4:
            indicators->first_target_z = -0x10;
            indicators->second_target_z = -0xB0;
        }

        for (child_index = 1; child_index >= 0; child_index--) {
            child_obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (child_obj != 0) {
                child_state = NODE_BODY(child_obj);
                child_obj->update_callback = apply_minigame_object_tint;
                register_node(child_obj, project_sprite_chain);
                kind = (s32)child_obj->sprite;
                sprite = (SpriteFrameState *)kind;
                sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                color = COLOR_NEUTRAL;
                sprite->scale_x = sprite->scale_y = ONE / 2;
                sprite->source = minigame_paired_indicator_sprite_source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = color;
                child_state->source = indicators;
                child_state->use_first = child_index;
            }
        }
        indicators->state = 1;
        break;

    case 1:
        break;

    default:
        return;
    }

    indicators->blink_ticks++;
    if (((indicators->blink_ticks >> 2) & 1) != 0) {
        mask_index = indicators->kind;
        color = (s32)indicators->owner;
        if ((((SlotMachineBody *)color)->win_flags & indicator_blink_flag_masks[mask_index]) != 0) {
            indicators->blink_color = 0;
        } else {
            indicators->blink_color = 0x00FFFFFF;
        }
    } else {
        indicators->blink_color = 0x00FFFFFF;
    }
    if (indicators->owner->bet >= indicators->threshold) {
        s32 first_step = (indicators->first_target_z - indicators->first_z) >> 1;
        s32 second_step = (indicators->second_target_z - indicators->second_z) >> 1;

        indicators->first_z += first_step;
        indicators->second_z += second_step;
        indicators->flags &= ~1;
        return;
    }

    indicators->first_z += (-0x60 - indicators->first_z) >> 1;
    second_pos = (u16)indicators->second_z + ((-0x60 - indicators->second_z) >> 1);
    indicators->second_z = second_pos;
    abs_rest_distance = abs(second_pos + 0x60);
    if (abs_rest_distance < 2) {
        indicators->flags |= 1;
    }

}

