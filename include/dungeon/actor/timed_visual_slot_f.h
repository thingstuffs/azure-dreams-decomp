#ifndef INCLUDE_DUNGEON_ACTOR_TIMED_VISUAL_SLOT_F_H
#define INCLUDE_DUNGEON_ACTOR_TIMED_VISUAL_SLOT_F_H

/* Functions defined in src/dungeon/monster/zu/update_zu_bark_slot_copy.c. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

extern u8 timed_visual_slot_f_return_frames[];
extern u8 timed_visual_slot_f_wait_frames[];

void update_zu_bark_slot_f(ActorRecord *body, ObjectPosition *motion_input, SpriteFrameState *sprite, ActorRecord *actor);

#include "dungeon/actor/timed_visual_scale_steps.h"
extern const ParameterRecord5 zu_slot_f_timed_effect_scale_x_steps;
extern const ParameterRecord5 zu_slot_f_timed_effect_scale_y_steps;
#endif
