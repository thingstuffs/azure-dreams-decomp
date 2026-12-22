#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/beldo/expanding_fade.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"




/* Copy the effect position, expand and fade its primitive, and flag expiration. */
void expand_fade_effect_and_expire(BeldoExpandingFadeBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 ticks_left;
    s32 shade;
    u16 extent;
    ObjectPosition *source_position;

    source_position = effect->source_position;
    position->x.w.i = source_position->x.w.i;
    position->y.w.i = source_position->y.w.i;
    position->z.w.i = source_position->z.w.i;

    extent = sprite->scale_y + 0x320;
    sprite->scale_x = sprite->scale_y = extent;

    ticks_left = effect->ticks_left - 1;
    shade = (s32)(ticks_left * 0x50) / (s16)effect->duration;
    effect->ticks_left = (u16)ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
    advance_sprite_animation_and_textures(sprite);

    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
