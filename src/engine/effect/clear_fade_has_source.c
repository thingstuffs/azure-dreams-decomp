#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"

/* Clears the fade manager's has_source flag when its fade ends. */
void clear_fade_has_source(FadeManagerBody *fade, SpriteFrameState *unused_sprite) {
    fade->has_source = 0;
}
