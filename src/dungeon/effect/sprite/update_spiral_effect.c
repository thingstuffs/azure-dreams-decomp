#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"

/* Updates a spiraling effect's motion and color, and removes it once it has risen more than 96 units above its
 * center. */
void update_spiral_effect(RadialEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 radius_step;
    s32 velocity_y;
    s32 velocity_z;
    s32 radius;
    u32 red;
    u32 green;
    u32 blue;

    velocity_y = position->velocity_y.v;
    velocity_z = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += velocity_y;
    position->z.v += velocity_z;

    switch (effect->stage) {
    case SPIRAL_RISE:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }

        position->x.w.i = (effect->center.x + ((rsin((s16)effect->angle) * effect->radius.w.i) >> 12));
        position->y.w.i = (effect->center.y + ((rcos((s16)effect->angle) * effect->radius.w.i) >> 12));

        position->velocity_z.v += (-0x20000) +
                                  ((rand() & 0xFF) << 9);
        effect->angle = (s16)(effect->angle + 0x80 +
                              (rand() & 0x3F));

        effect->radius_speed.v += effect->radius_accel;
        radius_step = effect->radius_speed.v;
        radius = effect->radius.v;
        if (radius <= 0) {
            radius_step >>= 2;
            effect->radius.v = radius_step + radius;
        } else {
            effect->radius.v = radius + radius_step;
        }

        red = sprite->color.c.r;
        green = sprite->color.c.g;
        sprite->color.c.r = red - (red >> 4);
        sprite->color.c.g = green - (green >> 4);
        blue = sprite->color.c.b;
        sprite->color.c.b = blue - (blue >> 4);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }

        if (position->z.w.i < effect->center.z - 96) {
            effect->stage++;
        }
        break;
    case SPIRAL_REMOVE:
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
        break;
    }
}
