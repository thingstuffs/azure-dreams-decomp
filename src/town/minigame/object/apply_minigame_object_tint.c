#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/paired_indicators.h"
#include "shared/entity.h"
#include "town/minigame/object.h"

/* Keep an indicator sprite in step with its source: hidden or shown, its color, and one of the source's two
 * positions. */
void update_slot_pay_line_indicator_sprite(IndicatorChild *indicator, ObjectPosition *position, SpriteFrameState *render_state) {
    PairedIndicators *source;

    source = indicator->source;

    if (source->flags & INDICATORS_HIDDEN) {
        render_state->flags |= SPRITE_HIDDEN;
    } else {
        render_state->flags &= ~SPRITE_HIDDEN;
    }

    if (source->blink_color != PAY_LINE_BLACK) {
        render_state->color.word = COLOR_NEUTRAL;
    } else {
        render_state->color.word = COLOR_WHITE;
    }

    if (indicator->use_first != 0) {
        position->x.w.i = source->first.vx;
        position->y.w.i = source->first.vy;
        position->z.w.i = source->first.vz;
    } else {
        position->x.w.i = source->second.vx;
        position->y.w.i = source->second.vy;
        position->z.w.i = source->second.vz;
    }
}
