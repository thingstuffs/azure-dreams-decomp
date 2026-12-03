#ifndef DUNGEON_LEVEL_FLOOR_LABEL_H
#define DUNGEON_LEVEL_FLOOR_LABEL_H

#include "common.h"

struct ObjectPosition;
struct SpriteFrameState;

/* Body of the floor label while it slides, holds, and fades. */
typedef struct FloorLabelTransitionBody {
    u8 pad_00[4];
    s16 phase;
    s16 ticks_left;
    s16 target_x;
} FloorLabelTransitionBody;

void create_floor_label_sprite(s16 x, s16 y, s16 tinted, s32 render_param);
void draw_dungeon_value_and_label(void);
void update_effect_position_and_scale_transition(FloorLabelTransitionBody *transition,
                                                struct ObjectPosition *position,
                                                struct SpriteFrameState *appearance);

#endif
