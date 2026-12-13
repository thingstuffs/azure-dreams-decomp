#include "common.h"
#include "shared/game_state.h"
#include "records/Rec_func_80021E88_arg1.h"
#include "town/menu.h"
#include "town/minigame/object.h"
#include "town/minigame/effect.h"

#include "m2c_compat.h"
#include "shared/item_menu.h"

/* Updates the object transition state, height, and display values. */
#include "town/minigame.h"

void update_minigame_transition(MinigameTransitionObject *digit, ObjectPosition *position, LitMeshSprite *display) {
    s16 state;
    s16 transition_pending;
    s32 transition;
    u16 flags;
    TownEffect *owner;

    owner = digit->owner;
    transition = 0;
    if (owner->state == 0) {
        digit->state = 0;
    }
    if (GAME_STATE->town_money >= 100U) {
        if (test_three_axis_box_overlap(casino_digit_bounds, position) != 0) {
            transition = 1;
        } else {
            display->mesh_index = transition_mode_sources[digit->index];
        }
    }

    state = digit->state;
    switch (state) {
    case 0:
        position->z.v += 0xFFF80000;
        if (position->z.v > 0) {
            return;
        }
        position->z.v = 0;
        display->color.word = 0x808080;
        digit->state = 1;
        return;

    case 1:
        transition_pending = transition;
        if (transition_pending) {
            if (digit->owner->phase == 3) {
                owner->flags |= 1;
                display->mesh_index = casino_digit_source_ids[digit->index];
                owner->phase = digit->index;
            }
        }
        if (owner->phase == 3) {
            return;
        }
        if (digit->owner->phase == digit->index) {
            digit->state = 3;
            return;
        }
        digit->state = 2;
        return;

    case 2:
        position->z.v += 0x80000;
        if (position->z.v > 0x3FFFFF) {
            position->z.v = 0x400000;
            return;
        }
        return;

    case 3:
        flags = owner->flags;
        if (flags & 1) {
            owner->flags = flags | 1;
            display->mesh_index = casino_digit_source_ids[digit->index];
        }
        return;
    default:
        return;
    }
}
