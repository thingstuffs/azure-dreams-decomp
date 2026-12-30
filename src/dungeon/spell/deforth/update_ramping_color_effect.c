#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect.h"

/* Grow the glow for 32 ticks, then shrink it for 32. Fade it in and out while cycling four palettes. */
void update_ramping_color_effect(OffsetColorEffectBody *effect, ObjectPosition *unused_position,
                                 SpriteFrameState *unused_sprite) {
    s16 elapsed_ticks;
    s16 clut_phase;
    s32 clut;
    s32 scaled_step;
    s16 tick;
    s32 ticks;
    u32 extent;
    u32 product;

    effect->owner->child_updates++;
    tick = ++effect->elapsed_ticks;
    ticks = tick;
    scaled_step = effect->max_extent << 11;
    if (ticks >= 32) {
        product = (64 - ticks) * scaled_step;
        extent = product >> 16;
    } else {
        product = ticks * scaled_step;
        extent = product >> 16;
    }

    effect->extent = extent;
    elapsed_ticks = effect->elapsed_ticks;
    if (elapsed_ticks >= 64) {
        NODE_MARK_REMOVE(effect);
        return;
    }
    if (elapsed_ticks < 16) {
        effect->brightness = effect->elapsed_ticks << 3;
    } else if (elapsed_ticks < 48) {
        effect->brightness = COLOR_NEUTRAL_LEVEL;
    } else {
        effect->brightness = -0x80 - ((elapsed_ticks - 48) * 8);
    }

    clut_phase = effect->elapsed_ticks % RAMP_CLUT_PALETTE_COUNT;
    switch (clut_phase) {
    case 0:
        clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        break;
    case 1:
        clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        break;
    case 2:
        clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        break;
    case 3:
        clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        break;
    default:
        return;
    }
    effect->clut = clut;
}
