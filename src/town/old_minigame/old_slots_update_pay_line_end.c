#include "common.h"
#include "town/paired_indicators.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Update of one end of a pay line: puts it at the line's first or second point and hides or brightens it as the line
 * says. */
void old_slots_update_pay_line_end(IndicatorChild *control, ObjectPosition *position, SpriteFrameState *sprite) {
    PairedIndicators *source = control->source;

    if (source->flags & INDICATORS_HIDDEN) {
        sprite->flags |= SPRITE_HIDDEN;
    } else {
        sprite->flags &= ~SPRITE_HIDDEN;
    }

    if (source->blink_color != PAY_LINE_BLACK) {
        sprite->color.word = COLOR_WHITE;
    } else {
        sprite->color.word = COLOR_NEUTRAL;
    }

    if (control->use_first != PAY_LINE_HIGH_X) {
        position->x.w.i = source->first.vx;
        position->y.w.i = source->first.vy;
        position->z.w.i = source->first.vz;
    } else {
        position->x.w.i = source->second.vx;
        position->y.w.i = source->second.vy;
        position->z.w.i = source->second.vz;
    }
}
