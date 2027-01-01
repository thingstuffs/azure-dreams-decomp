#ifndef TOWN_PAIRED_INDICATORS_H
#define TOWN_PAIRED_INDICATORS_H

#include "common.h"
#include "shared/object_node.h"
#include "sdk/libgte_matrix.h"

struct SlotMachineBody;

#define INDICATORS_HIDDEN 1 /* PairedIndicators.flags */

/* Both town indicator initializers fill two position triples. Their child
 * callbacks copy one triple into ObjectPosition and mirror the hidden bit. */
typedef struct PairedIndicators {
    struct SlotMachineBody *owner; /* its win flags blink the indicator, its bet reveals it */
    SVECTOR first;
    SVECTOR second;
    s32 blink_color;
    s16 state;
    s16 blink_ticks;
    s16 first_target_z;
    s16 second_target_z;
    u16 minimum_bet;
    s16 pay_line;
    u16 flags;
} PairedIndicators;

/* PairedIndicators.state separates endpoint creation from regular updates. */
enum PayLineState {
    PAY_LINE_SETUP = 0, /* Choose the line heights and create both endpoint sprites */
    PAY_LINE_UPDATE = 1, /* Blink the line and move its ends according to the current bet */
};

/* PairedIndicators.blink_color sets the line color and controls the brightness of its ends. */
#define PAY_LINE_BLACK 0 /* Draw a black line during the dark part of the blink */

/* PairedIndicators.pay_line selects the two target heights and the win flag for one line. */
enum PayLine {
    PAY_LINE_MIDDLE = 0, /* Keep both ends at the middle row */
    PAY_LINE_UPPER = 1, /* Raise both ends to the upper row */
    PAY_LINE_LOWER = 2, /* Lower both ends to the bottom row */
    PAY_LINE_FIRST_HIGH = 3, /* Raise the first end and lower the second */
    PAY_LINE_SECOND_HIGH = 4, /* Lower the first end and raise the second */
};

/* ObjectNodeHeader precedes this body; nonzero selects the first indicator. */
typedef struct IndicatorChild {
    PairedIndicators *source;
    u8 pad_04[4];
    s16 use_first;
} IndicatorChild;

/* IndicatorChild.use_first selects an end by world X, regardless of the line's slope. */
enum PayLineEndpoint { PAY_LINE_HIGH_X = 0, PAY_LINE_LOW_X = 1 };

struct ObjectPosition;
struct SpriteFrameState;
void old_slots_update_pay_line_end(IndicatorChild *control, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

extern u8 paired_indicator_sprite_source[16];
s32 old_slots_draw_pay_lines(struct PairedIndicators *indicators, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);
void old_slots_update_pay_line(struct PairedIndicators *hud, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);

#endif
