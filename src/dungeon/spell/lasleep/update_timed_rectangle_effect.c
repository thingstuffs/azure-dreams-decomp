#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"




#include "dungeon/effect/sprite/render_rotated_effect_quads.h"

#include "dungeon/data.h"

/* OrbChildEffect.state controls the rectangle drawn over the target. */
enum OrbRectangleState {
    ORB_RECT_REVEAL = 0, /* Reveal the sprite and draw its first frame */
    ORB_RECT_DRAW = 1, /* Draw the wave and fade the rectangle in and out */
    ORB_RECT_DONE = 2, /* Signal the parent and remove the rectangle after its last frame */
};

/* Updates a timed rectangle effect, fading its color in and out and marking completion. */
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GpuRectBuffer clip;
    SignedPair16 pos;
    s16 frame;

    clip.rect = timed_rectangle_effect_rect_init;
    pulsing_orb_part_updated = ORB_PART_UPDATED;
    switch (effect->state) {
    case ORB_RECT_REVEAL:
        effect->state++;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;
    case ORB_RECT_DRAW:
        break;
    default:
        return;
    }
    clip.rect.x = 0x340;
    clip.rect.y = 0x100;
    clip.rect.w = 0x60;
    clip.rect.h = 0x40;
    pos.x = 0x370;
    pos.y = 0x120;
    draw_effect_and_restore_clip(effect->ramp, &clip, &pos, 1, 1);
    frame = effect->ticks;
    if (frame < 0x15) {
        sprite->color.c.b = (frame << 7) / 20;
        sprite->color.c.g = (effect->ticks << 7) / 20;
        sprite->color.c.r = (effect->ticks << 7) / 20;
    }
    if (effect->ticks >= 0x51) {
        sprite->color.c.b = ((0x64 - effect->ticks) << 7) / 20;
        sprite->color.c.g = ((0x64 - effect->ticks) << 7) / 20;
        sprite->color.c.r = ((0x64 - effect->ticks) << 7) / 20;
    }
    effect->ticks++;
    if (effect->ticks >= 0x65) {
        effect->ticks = 0;
        effect->state++;
        effect->spell->flash_done = 1;
        NODE_MARK_REMOVE(effect);
    }
}
