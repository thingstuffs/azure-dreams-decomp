/* Initializes neutral-colored primitives and updates timed scale effects. */
#include "town/menu/primitive_scale_effect_g00581.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "shared/sprite_frame_state.h"

/* Update scale from elapsed ticks and advance when the countdown expires. */
void update_scale_effect_and_advance(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->scale_x = ((object->unk_90 - object->timer) * 8) + 0x1000;
    sprite->scale_y = ONE - ((object->unk_90 - object->timer) * 2);
    object->timer--;
    if (object->timer < 0) {
        initialize_neutral_primitive(object, position, sprite);
    }
}

/* Initialize object data and mode, and set the primitive color to neutral gray. */
void initialize_neutral_primitive(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    object->state_callback = update_opposing_scale_effect;
    object->timer = 0x16;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
}
