#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"

/* Starts the fade-out; a fade that stands at neutral brightness is first set to additive blending at 0x60. */
void begin_fade_out_intensity(void) {
    FadeManagerBody *manager = &fade_manager_state;
    SpriteFrameState *sprite = NODE_HEADER(manager)->sprite;

    if (sprite->color.c.r == COLOR_NEUTRAL_LEVEL) {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x60;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    }

    fade_manager_state.step = fade_manager_step_out;
    set_fade_has_source(manager, sprite);
}
