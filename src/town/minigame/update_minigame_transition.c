#include "common.h"
#include "shared/game_state.h"
#include "records/Rec_func_80021E88_arg1.h"
#include "town/menu.h"
#include "town/minigame/object.h"
#include "town/minigame/effect.h"

typedef struct S_80021E88_4 {
    u8 pad_00[0x22];
    s16 unk_22;
} S_80021E88_4;   /* ((MinigameTransitionObject *)arg0)->unk_04 in update_minigame_transition */

extern u8 casino_digit_bounds[];
#include "m2c_compat.h"
#include "shared/item_menu.h"
extern s32 casino_digit_source_ids[];

/* Updates the object transition state, height, and display values. */
#include "town/minigame.h"

void update_minigame_transition(MinigameTransitionObject *controller, ObjectPosition *position, SpriteFrameState *display) {
    s16 state;
    s16 transition_pending;
    s32 transition;
    u16 flags;
    TownEffect *object;

    object = controller->object;
    transition = 0;
    if (object->state == 0) {
        controller->state = 0;
    }
    if (GAME_STATE->town_money >= 100U) {
        if (test_three_axis_box_overlap(casino_digit_bounds, position) != 0) {
            transition = 1;
        } else {
            display->source = transition_mode_sources[controller->mode];
        }
    }

    state = controller->state;
    switch (state) {
    case 0:
        position->z.v += 0xFFF80000;
        if (position->z.v > 0) {
            return;
        }
        position->z.v = 0;
        display->color.word = 0x808080;
        controller->state = 1;
        return;

    case 1:
        transition_pending = transition;
        if (transition_pending) {
            if (((S_80021E88_4 *)(controller->object))->unk_22 == 3) {
                object->flags |= 1;
                display->source = casino_digit_source_ids[controller->mode];
                object->phase = controller->mode;
            }
        }
        if (object->phase == 3) {
            return;
        }
        if (((S_80021E88_4 *)(controller->object))->unk_22 == controller->mode) {
            controller->state = 3;
            return;
        }
        controller->state = 2;
        return;

    case 2:
        position->z.v += 0x80000;
        if (position->z.v > 0x3FFFFF) {
            position->z.v = 0x400000;
            return;
        }
        return;

    case 3:
        flags = object->flags;
        if (flags & 1) {
            object->flags = flags | 1;
            display->source = casino_digit_source_ids[controller->mode];
        }
        return;
    default:
        return;
    }
}
