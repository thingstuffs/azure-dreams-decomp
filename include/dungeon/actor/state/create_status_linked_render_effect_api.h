#ifndef DUNGEON_ACTOR_STATE_CREATE_STATUS_LINKED_RENDER_EFFECT_API_H
#define DUNGEON_ACTOR_STATE_CREATE_STATUS_LINKED_RENDER_EFFECT_API_H

#include "common.h"

struct ObjectNodeHeader;
struct ObjectPosition;
struct SpritePartCommand;

/* sprite_source is the command list of the transition sprite; most monsters pass the one saved from their own sprite
 * (SpriteFrameState.source). */
struct ObjectNodeHeader *create_status_linked_render_effect(struct ObjectPosition *source_pos,
                                                            struct SpritePartCommand *sprite_source,
                                                            s16 vertex_y_offset, s8 *status);

#endif
