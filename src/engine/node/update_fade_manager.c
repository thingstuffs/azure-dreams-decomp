#include "common.h"
#include "shared/game_work.h"

#include "engine/effect.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* If a step runs and leaves the node marked for removal, return. Otherwise update draw registration
 * and set the integer part of z to 5 while Triangle is held or 16 when released. */
void update_fade_manager(FadeManagerBody *fade, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *game_work;
    s32 triangle_or_z;
    void (*callback)(FadeManagerBody *, ObjectPosition *, SpriteFrameState *) = fade->step;

    game_work = &g_game_work;
    if (callback != NULL) {
        callback(fade, position, sprite);
        if ((NODE_HEADER(fade)->flags & NODE_REMOVE) != 0) {
            return;
        }
    }

    update_fade_draw_registration(fade, sprite);
    triangle_or_z = game_work->controller.held & PAD_TRIANGLE;
    if (triangle_or_z != 0) {
        triangle_or_z = 5;
    } else {
        triangle_or_z = 0x10;
    }
    position->z.w.i = triangle_or_z;
}
