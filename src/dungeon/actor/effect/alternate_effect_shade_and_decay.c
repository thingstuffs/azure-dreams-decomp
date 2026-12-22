#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/alternating_shade.h"



/* Alternate the effect shade, decay its intensity, and flag expiration. */
void alternate_effect_shade_and_decay(AlternatingShadeBody *effect, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite)
{
    u16 frame;
    u16 intensity;
    u32 shade;
    s32 decay;
    s32 ticks_left;
    effect->frame++;
    if ((s16)effect->frame & 1) {
        shade = (u8)effect->intensity;
    } else {
        shade = effect->intensity >> 3;
    }
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
    intensity = effect->intensity;
    decay = (s16)intensity >> 4;
    effect->intensity = intensity - decay;
    effect->ticks_left--;
    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
