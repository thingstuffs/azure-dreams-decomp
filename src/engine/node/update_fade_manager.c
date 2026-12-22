#include "common.h"
#include "shared/game_work.h"

#include "engine/effect.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Runs the fade manager's step, then updates its registration and sets the position marker unless removal was requested. */
void update_fade_manager(FadeManagerBody *fade, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *runtime_state;
    s32 field_value;
    void (*callback)(FadeManagerBody *, ObjectPosition *, SpriteFrameState *) = fade->step;

    runtime_state = &g_game_work;
    if (callback != 0) {
        callback(fade, position, sprite);
        if ((NODE_HEADER(fade)->flags & NODE_REMOVE) != 0) {
            return;
        }
    }

    update_fade_draw_registration(fade, sprite);
    field_value = ((u32)runtime_state->buttons) & PAD_TRIANGLE;
    if (field_value != 0) {
        field_value = 5;
    } else {
        field_value = 0x10;
    }
    position->z.w.i = field_value;
}
