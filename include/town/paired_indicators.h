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
    u16 threshold;
    s16 pay_line;
    u16 flags;
} PairedIndicators;

/* ObjectNodeHeader precedes this body; nonzero selects the first indicator. */
typedef struct IndicatorChild {
    PairedIndicators *source;
    u8 pad_04[4];
    s16 use_first;
} IndicatorChild;

struct ObjectPosition;
struct SpriteFrameState;
void old_slots_update_pay_line_end(IndicatorChild *control, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern u8 paired_indicator_sprite_source[16];
s32 old_slots_draw_pay_lines(struct PairedIndicators *indicators, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void old_slots_update_pay_line(struct PairedIndicators *hud, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

#endif
