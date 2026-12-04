#include "shared/entity.h"
#include "town/scene/animation.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/vector.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

#ifndef NULL
#define NULL 0
#endif

#include "m2c_compat.h"

/* Creates an object and initializes its position and sprite data. */
void create_rising_score_sprite(const RisingScoreSpawn *init_data, s32 y_position)
{
    ObjectPosition *position;
    ObjectNodeHeader *object;
    RisingScoreSpawn *body;
    SpriteFrameState *sprite;

    object = func_800373DC(0x136);
    if (object != NULL) {
        body = NODE_BODY(object);
        *body = *init_data;
        object->update_callback = animate_rising_effect_object;
        func_8003BC18(object, score_sprite_draw_callback_address);
        position = object->position;
        sprite = object->sprite;
        position->x.v = 0x05380000;
        position->y.v = y_position;
        position->z.v = 0xFFE00000;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->source = (s32)rising_score_sprite_source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = 0x808080;
        sprite->flags = sprite->flags | 0x80;
    }
}
