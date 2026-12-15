#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"




#include "dungeon/effect/sprite/render_rotated_effect_quads.h"

typedef struct TimedRectangleWork {
    RECT rect;
    SignedPair16 pos;
} TimedRectangleWork;

#include "dungeon/data.h"

/* Updates a timed rectangle effect, fading its color in and out and marking completion. */
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused, SpriteFrameState *sprite)
{
    TimedRectangleWork work;
    s16 next_frame;
    s16 state;
    s16 frame;
    s32 one;
    s16 rect_x;
    u16 flags;
    RECT *rect_template;

    rect_template = &timed_rectangle_effect_rect_init;
    work.rect = *rect_template;
    rectangle_effect_updated = 1;
    state = effect->state;
    switch (state) {
    case 0:
    effect->state = (s16)((u16)effect->state + 1);
    flags = sprite->flags;
    flags &= 0xFF7F;
    sprite->flags = flags;
        break;
    case 1:
        break;
    default:
        return;
    }
    rect_x = 0x340;
    work.rect.x = rect_x;
    work.rect.y = 0x100;
    work.rect.w = 0x60;
    work.rect.h = 0x40;
    work.pos.x = 0x370;
    work.pos.y = 0x120;
    one = 1;
    draw_effect_and_restore_clip(effect->ramp, &work.rect, &work.pos, one, one);
    frame = effect->ticks;
    if (frame < 0x15) {
        sprite->color.c.b = (s8)((frame << 7) / 20);
        sprite->color.c.g = (s8)((effect->ticks << 7) / 20);
        sprite->color.c.r = (s8)((effect->ticks << 7) / 20);
    }
    if (effect->ticks >= 0x51) {
        sprite->color.c.b = (s8)(((0x64 - effect->ticks) << 7) / 20);
        sprite->color.c.g = (s8)(((0x64 - effect->ticks) << 7) / 20);
        sprite->color.c.r = (s8)(((0x64 - effect->ticks) << 7) / 20);
    }
    next_frame = (u16)effect->ticks + 1;
    effect->ticks = next_frame;
    if (next_frame >= 0x65) {
        effect->ticks = 0;
        effect->state = (s16)((u16)effect->state + 1);
        effect->spell->flash_done = one;
        NODE_HEADER(effect)->flags = (u16)(NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
