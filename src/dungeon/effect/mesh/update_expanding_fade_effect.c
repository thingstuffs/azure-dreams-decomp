#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/mesh.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"






/* Expand and fade a spiraling effect while updating its position. */
void update_expanding_fade_effect(ExpandingFadeEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 age;
    u8 brightness;

    effect->age++;
    if ((s16) effect->age >= 0xA) {
        brightness = sprite->color.c.b - 0x10;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }
    effect->angle += 0x100;
    effect->radius++;
    effect->height_offset = (u16) (effect->height_offset - 8) - (rand() % 9);
    if ((u16) sprite->scale_x < 0x400U) {
        sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x40);
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    position->x.v = (s32) (effect_position_source->x.v + (((rsin(effect->angle)
        >> 4) * effect->radius) << 8));
    position->y.v = (s32) (effect_position_source->y.v
        + (((rcos(effect->angle) >> 4) * effect->radius)
           << 8));
    position->z.w.i = (effect_position_source->z.w.i
        + effect->height_offset);
}
