#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"


/* Update a spiraling effect's motion and color, then retire it below its height limit. */
void update_spiral_effect(RadialEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 radius_step;
    s32 velocity_y;
    s32 velocity_z;
    s32 radius;
    u32 red;
    u32 green;
    u32 blue;
    s16 state;

    velocity_y = motion->velocity_y.v;
    velocity_z = motion->velocity_z.v;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += velocity_y;
    motion->z.v += velocity_z;

    state = effect->stage;
    switch (state) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
        }

        motion->x.w.i = (s16)(effect->center_x +
            ((rsin((s16)effect->angle) *
              effect->unk_1C.at02.v) >> 12));
        motion->y.w.i = (s16)(effect->center_y +
            ((rcos((s16)effect->angle) *
              effect->unk_1C.at02.v) >> 12));

        motion->velocity_z.v += 0xFFFE0000 +
            ((rand() & 0xFF) << 9);
        effect->angle = (s16)(effect->angle + 0x80 +
            (rand() & 0x3F));

        effect->radius_speed += effect->radius_accel;
        radius_step = effect->radius_speed;
        radius = effect->unk_1C.at00.v;
        if (radius <= 0) {
            radius_step >>= 2;
            effect->unk_1C.at00.v = radius_step + radius;
        } else {
            effect->unk_1C.at00.v = radius + radius_step;
        }

        red = sprite->color.c.r;
        green = sprite->color.c.g;
        sprite->color.c.r = red - (red >> 4);
        sprite->color.c.g = green - (green >> 4);
        blue = sprite->color.c.b;
        sprite->color.c.b = blue - (blue >> 4);
        if (sprite->flags & 0x6000) {
            sprite->unk_04 = 0;
            sprite->frame_ticks = 0;
        }

        if (motion->z.w.i < effect->start_z - 0x60) {
            effect->stage++;
        }
        break;
    case 1:
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        (*(u16 *)((u8 *)effect + (-2))) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
