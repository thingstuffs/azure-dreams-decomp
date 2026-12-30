#ifndef ENGINE_EFFECT_CD_CUE_EFFECT_TRIGGERS_H
#define ENGINE_EFFECT_CD_CUE_EFFECT_TRIGGERS_H

#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"

struct ObjectNodeHeader;



extern void trigger_staged_motion_effect(struct ObjectNodeHeader *);
extern void trigger_sine_motion_effect(struct ObjectNodeHeader *node);
extern void trigger_timed_animation_sequence(struct ObjectNodeHeader *node);
extern void trigger_fade_in_out_effect(struct ObjectNodeHeader *);
extern void trigger_color_fade_effect(struct ObjectNodeHeader *);


#endif
