#include "common.h"
#include "shared/game_state.h"
#include "town/menu.h"
#include "town/minigame/object.h"
#include "town/minigame/effect.h"

#include "shared/item_menu.h"

/* Raise the betting field. If the player has at least 100 in town money and no field is selected, overlap with the
 * player's active attachment box selects this field. Lower it if another field is chosen. */
#include "town/minigame.h"
#include "town/scene/animation.h"

void update_wheel_bet_field(BettingPanel *digit, ObjectPosition *position, LitMeshSprite *display) {
    s16 can_choose;
    s32 on_field;
    u16 flags;
    BettingGame *owner;

    owner = digit->game;
    on_field = 0;
    if (owner->state == WHEEL_RESET) {
        digit->state = WHEEL_FIELD_COME;
    }
    if (GAME_STATE->town_money >= 100U) {
        if (test_three_axis_box_overlap(casino_field_bounds, position) != 0) {
            on_field = 1;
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
        can_choose = on_field;
        if (can_choose) {
            if (digit->game->selection == WHEEL_NO_FIELD) {
                owner->flags |= WHEEL_CHOICE_MADE;
                display->mesh_index = casino_field_mesh_ids[digit->index];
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
            display->mesh_index = casino_field_mesh_ids[digit->index];
        }
        return;
    default:
        return;
    }
}
