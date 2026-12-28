#include "common.h"
#include "shared/game_state.h"
#include "town/menu.h"
#include "town/minigame/object.h"
#include "town/minigame/effect.h"

#include "shared/item_menu.h"

/* Updates the object transition state, height, and display values. */
#include "town/minigame.h"
#include "town/scene/animation.h"

void update_wheel_bet_field(BettingPanel *digit, ObjectPosition *position, LitMeshSprite *display) {
    s16 transition_pending;
    s32 transition;
    u16 flags;
    BettingGame *owner;

    owner = digit->game;
    transition = 0;
    if (owner->state == WHEEL_RESET) {
        digit->state = WHEEL_FIELD_COME;
    }
    if (GAME_STATE->town_money >= 100U) {
        if (test_three_axis_box_overlap(casino_digit_bounds, position) != 0) {
            transition = 1;
        } else {
            display->mesh_index = casino_idle_field_mesh_ids[digit->index];
        }
    }

    switch (digit->state) {
    case WHEEL_FIELD_COME:
        position->z.v += WORLD_UNITS(-8);
        if (position->z.v > 0) {
            return;
        }
        position->z.v = 0;
        display->color.word = COLOR_NEUTRAL;
        digit->state = WHEEL_FIELD_OPEN;
        return;

    case WHEEL_FIELD_OPEN:
        transition_pending = transition;
        if (transition_pending) {
            if (digit->game->selection == WHEEL_NO_FIELD) {
                owner->flags |= WHEEL_CHOICE_MADE;
                display->mesh_index = casino_digit_source_ids[digit->index];
                owner->selection = digit->index;
            }
        }
        if (owner->selection == WHEEL_NO_FIELD) {
            return;
        }
        if (digit->game->selection == digit->index) {
            digit->state = WHEEL_FIELD_CHOSEN;
            return;
        }
        digit->state = WHEEL_FIELD_GO;
        return;

    case WHEEL_FIELD_GO:
        position->z.v += WORLD_UNITS(8);
        if (position->z.v > 0x3FFFFF) {
            position->z.v = WORLD_UNITS(64);
            return;
        }
        return;

    case WHEEL_FIELD_CHOSEN:
        flags = owner->flags;
        if (flags & WHEEL_CHOICE_MADE) {
            owner->flags = flags | WHEEL_CHOICE_MADE;
            display->mesh_index = casino_digit_source_ids[digit->index];
        }
        return;
    default:
        return;
    }
}
