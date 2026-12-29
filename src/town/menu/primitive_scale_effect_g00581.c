/* Widen the sprite and shorten it as the timer runs down. At expiry set it to neutral gray and start the opposing
 * scale effect. */
#include "town/menu/primitive_scale_effect_g00581.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "shared/sprite_frame_state.h"

/* Update scale from elapsed ticks and advance when the countdown expires. */
void update_scale_effect_and_advance(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->scale_x = ((object->work_90 - object->timer) * 8) + 0x1000;
    sprite->scale_y = ONE - ((object->work_90 - object->timer) * 2);
    object->timer--;
    if (object->timer < 0) {
        start_opposing_scale_effect(object, position, sprite);
    }
}

/* Start the opposing scale effect with a timer of 22 and a neutral gray sprite. */
void start_opposing_scale_effect(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object->state_callback = update_opposing_scale_effect;
    object->timer = 0x16;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
}
