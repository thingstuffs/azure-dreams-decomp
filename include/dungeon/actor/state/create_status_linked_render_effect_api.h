#ifndef DUNGEON_ACTOR_STATE_CREATE_STATUS_LINKED_RENDER_EFFECT_API_H
#define DUNGEON_ACTOR_STATE_CREATE_STATUS_LINKED_RENDER_EFFECT_API_H

#include "common.h"

struct ObjectPosition;

/* render_param is the transition sprite source each monster saved from its own sprite (SpriteFrameState.source). */
void *create_status_linked_render_effect(struct ObjectPosition *source_pos, struct SpritePartCommand *sprite_source, s16 initial_state, s8 *status);

#endif
