#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/paired_indicators.h"
#include "shared/entity.h"
#include "town/minigame/object.h"

/* Apply object flags and tint, and copy the selected value triplet. */
void apply_minigame_object_tint(IndicatorChild *indicator, ObjectPosition *position, SpriteFrameState *render_state) {
    PairedIndicators *source;

    source = indicator->source;

    if (source->flags & 1) {
        render_state->flags |= SPRITE_HIDDEN;
    } else {
        render_state->flags &= ~SPRITE_HIDDEN;
    }

    if (source->blink_color != 0) {
        render_state->color.word = COLOR_NEUTRAL;
    } else {
        render_state->color.word = 0xFFFFFF;
    }

    if (indicator->use_first != 0) {
        position->x.w.i = source->first_x;
        position->y.w.i = source->first_y;
        position->z.w.i = source->first_z;
    } else {
        position->x.w.i = source->second_x;
        position->y.w.i = source->second_y;
        position->z.w.i = source->second_z;
    }
}
