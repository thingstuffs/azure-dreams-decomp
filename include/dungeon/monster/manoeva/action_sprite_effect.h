#ifndef DUNGEON_MONSTER_MANOEVA_ACTION_SPRITE_EFFECT_H
#define DUNGEON_MONSTER_MANOEVA_ACTION_SPRITE_EFFECT_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

typedef struct ActionSpriteEffectBody {
    /* PAD: Bytes 0x00-0x17 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x18];
    SpriteFrameState *source;
    ObjectPosition *linked_position;
} ActionSpriteEffectBody;

void create_action_sprite_effect(ObjectNodeHeader *source);
void copy_linked_position_and_check_status(ActionSpriteEffectBody *object, ObjectPosition *dest, SpriteFrameState *status);

extern u8 manoeva_stopped_action_frames[];
#endif
