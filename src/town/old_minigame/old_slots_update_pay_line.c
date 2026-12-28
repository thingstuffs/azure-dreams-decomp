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
    SpriteFrameState *part;
    s32 i;
    s32 value;
    s32 init_kind;

    switch (hud->state) {
    case 0:
        hud->second.vx = 0x410;
        hud->first.vx = 0x340;
        hud->second.vy = 0x348;
        hud->first.vy = 0x348;
        hud->second.vz = -0x60;
        hud->first.vz = -0x60;

        init_kind = hud->pay_line;
        switch (init_kind) {
        case 0:
            value = -0x60;
            hud->second_target_z = value;
            hud->first_target_z = value;
            break;
        case 1:
            value = -0x98;
            hud->second_target_z = value;
            hud->first_target_z = value;
            break;
        case 2:
            value = -0x30;
            hud->second_target_z = value;
            hud->first_target_z = value;
            break;
        case 3:
            value = -0xB0;
            hud->first_target_z = value;
            value = -0x10;
            hud->second_target_z = value;
            break;
        case 4:
            value = -0x10;
            hud->first_target_z = value;
            value = -0xB0;
            hud->second_target_z = value;
        }

        for (i = 1; i >= 0; i--) {
            obj = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (obj != NULL) {
                obj->update_callback = old_slots_update_pay_line_end;
                register_node_8003BC18(obj, project_sprite_chain_8003C558);
                part = obj->sprite;
                part->scale_x = part->scale_y = ONE / 2;
                part->source = paired_indicator_sprite_source;
                part->frame_index = 0;
                part->frame_ticks = 0;
                part->color.word = COLOR_NEUTRAL;
                child = NODE_BODY(obj);
                child->source = hud;
                child->use_first = i;
            }
        }
        hud->state = 1;
        /* State zero continues with the per-frame update. */
    /* fallthrough */
    case 1:
        break;
    default:
        return;
    }

    hud->blink_ticks++;
    if ((hud->blink_ticks >> 2) & 1) {
        if ((hud->owner->win_flags &
             hud_indicator_win_flags[hud->pay_line]) != 0) {
            hud->blink_color = 0x00FFFFFF;
        } else {
            hud->blink_color = 0;
        }
    } else {
        hud->blink_color = 0;
    }

    if (hud->owner->bet >= hud->threshold) {
        s32 tx, x, ty, y;
        tx = hud->first_target_z;
        x = hud->first.vz;
        ty = hud->second_target_z;
        y = hud->second.vz;
        hud->first.vz = x + ((tx - x) >> 1);
        hud->second.vz = y + ((ty - y) >> 1);
        hud->flags &= ~INDICATORS_HIDDEN;
    } else {
        s32 x, y;
        x = hud->first.vz;
        y = hud->second.vz;
        x += (-0x60 - x) >> 1;
        y += (-0x60 - y) >> 1;
        hud->first.vz = x;
        hud->second.vz = y;
        if (abs(hud->second.vz + 0x60) < 2) {
            hud->flags |= INDICATORS_HIDDEN;
        }
    }
}
