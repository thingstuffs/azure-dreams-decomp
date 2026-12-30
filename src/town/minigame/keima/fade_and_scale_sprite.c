#include "common.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/person.h"

/* Fades the sprite, optionally enlarges it, and marks it for removal when the red channel reaches zero. */
void fade_and_scale_sprite(EffectScaleState *effect, struct ObjectPosition *position, SpriteFrameState *sprite) {
    u16 scale;
    u16 *flags;
    sprite->color.word += 0xFFEFEFF0U;
    if (effect->scale_enabled != 0) {
        scale = sprite->scale_y + 0x120;
        scale -= sprite->color.c.r >> 3;
        sprite->scale_x = sprite->scale_y = scale;
    }
    if (sprite->color.c.r == 0) {
        flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
