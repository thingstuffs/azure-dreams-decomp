#include "common.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/person.h"

extern s32 D_800814A0;
/* Fades the sprite, optionally enlarges it, and marks it for removal when the red channel reaches zero. */
void fade_and_scale_sprite(EffectScaleState *actor, struct ObjectPosition *position, SpriteFrameState *sprite) {
    u16 depth;
    u16 *flags;
    sprite->color.word += 0xFFEFEFF0U;
    if (actor->scale_enabled != 0) {
        depth = sprite->scale_y + 0x120;
        depth -= sprite->color.c.r >> 3;
        sprite->scale_x = sprite->scale_y = depth;
    }
    if (sprite->color.c.r == 0) {
        flags = &NODE_HEADER(actor)->flags;
        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
