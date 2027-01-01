#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/paired_indicators.h"
#include "shared/entity.h"
#include "town/minigame/object.h"

/* Keep an indicator sprite in step with its source: hidden or shown, its color, and one of the source's two
 * positions. */
void update_slot_pay_line_indicator_sprite(IndicatorChild *indicator, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    PairedIndicators *source;

    source = indicator->source;

    if (source->flags & INDICATORS_HIDDEN) {
        sprite->flags |= SPRITE_HIDDEN;
    } else {
        sprite->flags &= ~SPRITE_HIDDEN;
    }

    if (source->blink_color != PAY_LINE_BLACK) {
        sprite->color.word = COLOR_NEUTRAL;
    } else {
        sprite->color.word = COLOR_WHITE;
    }

    if (indicator->use_first != PAY_LINE_HIGH_X) {
        position->x.w.i = source->first.vx;
        position->y.w.i = source->first.vy;
        position->z.w.i = source->first.vz;
    } else {
        position->x.w.i = source->second.vx;
        position->y.w.i = source->second.vy;
        position->z.w.i = source->second.vz;
    }
}
