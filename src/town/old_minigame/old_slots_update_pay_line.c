#include "shared/object_node.h"
#include "town/paired_indicators.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "sdk/libc.h"
#include "town/scene.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/data.h"

/* A pay line of the older slot machine: creates its two end sprites, blinks on a win and moves the ends to their places when
 * the bet is high enough. */
void old_slots_update_pay_line(PairedIndicators *hud, struct ObjectPosition *unused_position,
                                         struct SpriteFrameState *unused_sprite) {
    u8 frame_pad[32];
    ObjectNodeHeader *obj;
    IndicatorChild *child;
    SpriteFrameState *sprite;
    s32 i;
    s32 target_z;
    s32 init_kind;

    switch (hud->state) {
    case PAY_LINE_SETUP:
        hud->second.vx = 0x410;
        hud->first.vx = 0x340;
        hud->second.vy = 0x348;
        hud->first.vy = 0x348;
        hud->second.vz = -0x60;
        hud->first.vz = -0x60;

        init_kind = hud->pay_line;
        switch (init_kind) {
        case PAY_LINE_MIDDLE:
            target_z = -0x60;
            hud->second_target_z = target_z;
            hud->first_target_z = target_z;
            break;
        case PAY_LINE_UPPER:
            target_z = -0x98;
            hud->second_target_z = target_z;
            hud->first_target_z = target_z;
            break;
        case PAY_LINE_LOWER:
            target_z = -0x30;
            hud->second_target_z = target_z;
            hud->first_target_z = target_z;
            break;
        case PAY_LINE_FIRST_HIGH:
            target_z = -0xB0;
            hud->first_target_z = target_z;
            target_z = -0x10;
            hud->second_target_z = target_z;
            break;
        case PAY_LINE_SECOND_HIGH:
            target_z = -0x10;
            hud->first_target_z = target_z;
            target_z = -0xB0;
            hud->second_target_z = target_z;
        }

        for (i = 1; i >= 0; i--) {
            obj = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (obj != NULL) {
                obj->update_callback = old_slots_update_pay_line_end;
                old_minigame_register_node(obj, old_minigame_project_sprite_chain);
                sprite = obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE / 2;
                sprite->source = paired_indicator_sprite_source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
                child = NODE_BODY(obj);
                child->source = hud;
                child->use_first = i;
            }
        }
        hud->state = PAY_LINE_UPDATE;
    /* fallthrough */
    case PAY_LINE_UPDATE:
        break;
    default:
        return;
    }

    hud->blink_ticks++;
    if ((hud->blink_ticks >> 2) & 1) {
        if ((hud->owner->win_flags &
             hud_indicator_win_flags[hud->pay_line]) != 0) {
            hud->blink_color = COLOR_WHITE;
        } else {
            hud->blink_color = PAY_LINE_BLACK;
        }
    } else {
        hud->blink_color = PAY_LINE_BLACK;
    }

    if (hud->owner->bet >= hud->threshold) {
        s32 first_target_z, first_z, second_target_z, second_z;
        first_target_z = hud->first_target_z;
        first_z = hud->first.vz;
        second_target_z = hud->second_target_z;
        second_z = hud->second.vz;
        hud->first.vz = first_z + ((first_target_z - first_z) >> 1);
        hud->second.vz = second_z + ((second_target_z - second_z) >> 1);
        hud->flags &= ~INDICATORS_HIDDEN;
    } else {
        s32 first_z, second_z;
        first_z = hud->first.vz;
        second_z = hud->second.vz;
        first_z += (-0x60 - first_z) >> 1;
        second_z += (-0x60 - second_z) >> 1;
        hud->first.vz = first_z;
        hud->second.vz = second_z;
        if (abs(hud->second.vz + 0x60) < 2) {
            hud->flags |= INDICATORS_HIDDEN;
        }
    }
}
