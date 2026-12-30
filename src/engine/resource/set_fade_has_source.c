#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"

/* Marks the fade manager as having a source when its sprite has one. */
void set_fade_has_source(FadeManagerBody *dest, SpriteFrameState *sprite) {
    if (sprite->source != NULL) {
        dest->has_source = 1;
    }
}
