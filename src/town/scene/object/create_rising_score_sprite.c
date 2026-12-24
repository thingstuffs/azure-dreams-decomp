#include "shared/entity.h"
#include "town/scene/animation.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/vector.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"



/* Creates an object and initializes its position and sprite data. */
void create_rising_score_sprite(const RisingEffectObject *init_data, s32 y_position, s32 unused)
{
    ObjectPosition *position;
    ObjectNodeHeader *object;
    RisingEffectObject *body;
    SpriteFrameState *sprite;

    object = allocate_flagged_object_node_800373DC(0x136);
    if (object != NULL) {
        body = NODE_BODY(object);
        *body = *init_data;
        object->update_callback = animate_rising_effect_object;
        register_node_8003BC18(object, score_sprite_draw_callback_address);
        position = object->position;
        sprite = object->sprite;
        position->x.v = 0x05380000;
        position->y.v = y_position;
        position->z.v = -0x200000;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = (s32)rising_score_sprite_source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->flags |= SPRITE_HIDDEN;
    }
}
